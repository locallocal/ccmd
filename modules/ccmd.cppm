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

// C++20 module interface for ccmd. The header stays the single source of
// truth: it is included in the global module fragment and the public names are
// re-exported with using-declarations, so `import ccmd;` and
// `#include <ccmd.h>` expose the same API and can be mixed in one program.

module;

#include "ccmd.h"

export module ccmd;

export namespace ccmd {
using ccmd::command;
}  // namespace ccmd

// cflag types that appear in the ccmd API (command::flag_set()) or that users
// specialize to register custom value types (flag_traits<T>).
export namespace cflag {
using cflag::c_value;
using cflag::flag;
using cflag::flag_file_format;
using cflag::flag_set;
using cflag::flag_traits;
using cflag::value;
}  // namespace cflag
