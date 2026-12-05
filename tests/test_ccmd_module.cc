// Copyright 2022 locallocal
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//    http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
// Exercises ccmd through `import ccmd;` instead of the header. Includes come
// before the import; see example/example_module.cc for why.

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

import ccmd;

namespace {

enum class mode { safe, fast };

}  // namespace

// Custom value types are registered by specializing cflag::flag_traits, which
// the module re-exports.
namespace cflag {

template <>
struct flag_traits<mode> {
    static const std::string& type_name() {
        static const std::string name = "mode";
        return name;
    }

    static std::string format(mode value) { return value == mode::safe ? "safe" : "fast"; }

    static bool parse(const std::string& text, mode& value) {
        if (text == "safe") {
            value = mode::safe;
            return true;
        }
        if (text == "fast") {
            value = mode::fast;
            return true;
        }
        return false;
    }

    static bool has_implicit_value() { return false; }
};

}  // namespace cflag

namespace {

std::shared_ptr<ccmd::command> make_command(const std::string& name, int* runs) {
    return std::make_shared<ccmd::command>(
        /* name       */ name,
        /* example    */ name + " [options].",
        /* usage      */ name + " [options].",
        /* help_long  */ "this is a module test command.",
        /* help_short */ "module test command.",
        /* run        */ [runs](const std::shared_ptr<ccmd::command>&) { ++*runs; });
}

}  // namespace

TEST(test_module, test_parse_flags_and_args) {
    int runs = 0;
    auto cmd = make_command("test", &runs);
    cmd->varp<int>("port", "p", 8080, "server port.");
    cmd->varp<bool>("verbose", "v", false, "verbose output.");
    cmd->var<std::string>("name", "ccmd", "name.");
    cmd->var<double>("ratio", 0.5, "ratio.");

    cmd->execute(std::vector<std::string>{"test", "-p", "9000", "-v", "--name=module", "--ratio=1.5", "rest"});

    EXPECT_EQ(runs, 1);
    EXPECT_EQ(cmd->var<int>("port"), 9000);
    EXPECT_TRUE(cmd->var<bool>("verbose"));
    EXPECT_EQ(cmd->var<std::string>("name"), "module");
    EXPECT_DOUBLE_EQ(cmd->var<double>("ratio"), 1.5);
    ASSERT_EQ(cmd->args().size(), 1u);
    EXPECT_EQ(cmd->args().front(), "rest");
}

TEST(test_module, test_subcommand) {
    int root_runs = 0;
    int sub_runs = 0;
    auto root = make_command("root", &root_runs);
    auto sub = make_command("sub", &sub_runs);
    sub->varp<int>("count", "c", 1, "count.");
    root->add_subcommand(sub);

    root->execute(std::vector<std::string>{"root", "sub", "--count=3"});

    EXPECT_EQ(root_runs, 0);
    EXPECT_EQ(sub_runs, 1);
    EXPECT_EQ(sub->var<int>("count"), 3);
    EXPECT_EQ(root->sub_commands().count("sub"), 1u);
}

TEST(test_module, test_custom_flag_traits) {
    int runs = 0;
    auto cmd = make_command("test", &runs);
    cmd->var<mode>("mode", mode::safe, "execution mode.");

    cmd->execute(std::vector<std::string>{"test", "--mode=fast"});

    EXPECT_TRUE(cmd->var<mode>("mode") == mode::fast);
}

TEST(test_module, test_flag_set_is_reachable) {
    int runs = 0;
    auto cmd = make_command("test", &runs);
    std::shared_ptr<cflag::flag_set> flags = cmd->flag_set();
    ASSERT_NE(flags, nullptr);
    EXPECT_TRUE(flags->args().empty());
}
