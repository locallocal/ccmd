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
// The same kind of program as example.cc, written against the C++20 module.
// Standard headers are included before `import ccmd;`: GCC rejects some
// standard headers that are included after an import of a module whose global
// module fragment already includes them.

#include <iostream>
#include <memory>
#include <string>

import ccmd;

int main(int argc, char* argv[]) {
    auto root = std::make_shared<ccmd::command>(
        /* name       */ "example-module",
        /* example    */ "example-module serve --port=8080 -v",
        /* usage      */ "example-module <command> [options]",
        /* help_long  */ "example-module shows ccmd used through 'import ccmd;'.",
        /* help_short */ "ccmd module example.");

    auto serve = std::make_shared<ccmd::command>(
        /* name       */ "serve",
        /* example    */ "example-module serve --port=8080 -v",
        /* usage      */ "serve [--port=port] [-v/--verbose]",
        /* help_long  */ "start a server.",
        /* help_short */ "start a server.",
        /* run        */
        [](const std::shared_ptr<ccmd::command>& active) {
            std::cout << "serve: port=" << active->var<int>("port") << " verbose=" << std::boolalpha
                      << active->var<bool>("verbose") << " name=" << active->var<std::string>("name") << std::endl;
        });
    serve->varp<int>("port", "p", 8080, "server port.");
    serve->varp<bool>("verbose", "v", false, "enable verbose output.");
    serve->var<std::string>("name", "ccmd", "server name.");
    root->add_subcommand(serve);

    root->execute(argc, argv);
    return 0;
}
