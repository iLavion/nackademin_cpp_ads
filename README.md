# Advertisement Display System (ADS)

Terminal-based advertisement display system billboard for my Nackademin C++ assignment.

## Features

| Name           | Description                                                             |
| -------------- | ----------------------------------------------------------------------- |
| Display        | Customer, message, and countdown. `n` shows the next ad                 |
| Weighted views | Views follow campaign weight, so 5000 gets 5x the views of 1000         |
| No repeat      | A customer never appears twice in a row when others are available       |
| Customers      | Create, rename, and remove. Removing a customer removes their campaigns |
| Campaigns      | Create, edit, and remove campaigns and their messages, weight, and time |
| Statistics     | Per-customer view counts for this run, plus simulate N views            |
| Reset          | Restore all data from `data/seed.json` and clear the statistics         |

## Requirements

| Requirement   | Details                             |
| ------------- | ----------------------------------- |
| OS            | Linux                               |
| Compiler      | C++23 (GCC 14+ or Clang 18+)        |
| Build         | CMake 3.20+ or xmake                |
| nlohmann/json | `<nlohmann/json.hpp>` (header-only) |
| cpp-terminal  | Vendored in `vendors/cpp-terminal`  |

| Dependency    | Arch/CachyOS    | Debian/Ubuntu        |
| ------------- | --------------- | -------------------- |
| nlohmann/json | `nlohmann-json` | `nlohmann-json3-dev` |

```sh
# Arch/CachyOS
sudo pacman -S nlohmann-json
# Debian/Ubuntu
sudo apt install nlohmann-json3-dev
```

## Build and run

CMake

```sh
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake
./build/cmake/nackademin_cpp_ads
```

xmake

```sh
xmake f -c -y
xmake build
xmake run
```

## Controls

| Input             | Action         |
| ----------------- | -------------- |
| Arrow keys / WASD | Move selection |
| Enter / Space     | Select         |
| `n`               | Next ad        |
| `e`               | Admin panel    |
| `q` / Esc         | Back           |
| Ctrl+C            | Quit           |
| Text input        | Type text      |
| Backspace         | Edit text      |
| Enter             | Accept input   |

## Project structure

```text
include
└── app.hh
src
├── campaigns
│   ├── campaigns.cc
│   ├── selector.cc
│   └── statistics.cc
├── core
│   ├── input.cc
│   └── ui.cc
├── main.cc
└── screens
    ├── admin.cc
    ├── billboard.cc
    ├── campaigns.cc
    ├── customers.cc
    ├── options.cc
    └── statistics.cc
tests
├── test_domain.cc
├── test_helpers.hh
├── test_main.cc
├── test_selection.cc
└── test_session.cc
```

## Design

`DataStore` holds the data itself, `AdSelector` decides which campaign plays next and `Statistics` keeps track of the viewcounts. The screens handle input and drawing and basically everything else lives in those three classes. Both the billboard and the simulator go through `select_next` so views are then counted the same way.

For picking ads I pretty much used a shuffle bag instead of a plain weighted draw since a plain draw can show the same customer twice in a row which is what we dont want. The bag divides the weights by their GCD and builds a cycle with no adjacent repeats, which gives the seed data the exact counts. When the quotas can't satisfy the no-repeat rule, it will then just fallback to a weighted draw. It is more code, but the result is pretty much predictable and easier to test than previously so i'd say it was worth it.

## Testing

```sh
ctest --test-dir build/cmake --output-on-failure
xmake build tests
xmake run tests
```

| #   | Test                               | Result                              |
| --- | ---------------------------------- | ----------------------------------- |
| 1   | Start the billboard                | Customer, message, & 20 s countdown |
| 2   | Press `n` or wait                  | Next ad, no customer twice in a row |
| 3   | Show statistics                    | Counts match views, total updates   |
| 4   | Simulate 100 views                 | Total goes up by 100                |
| 5   | Create a campaign without messages | Shows `0 msg` & is skipped          |
| 6   | Add a message to it                | Billboard can show it               |
| 7   | Reset data                         | Seed restored & statistics 0        |
| 8   | Break `.tmp/data.json`             | Load error & exit 1                 |
| 9   | Exit                               | Terminal & cursor restored          |

There are 25 checks in total and the seed run gives exact quotas with 0 repeats over 290,000 views which is pretty much the whole point of the shuffle bag (shocking ik). When you have two customers at 3:1 you can't keep both the no-repeat rule and the ratio, so no-repeat wins right there. Also, Broken JSON, bad weights or times, empty messages, and unknown or duplicate ids basically all exit with a clear error so you'll always know what went wrong. But yeah that's pretty much it, the project is finally done!

More in [TEST.md](./docs/TEST.md). UML in [UML v2](./docs/Nackademin_cpp_ads_UML_v2.drawio) ([png](./docs/Nackademin_cpp_ads_UML_v2.drawio.png)).

## Repository

https://github.com/iLavion/nackademin_cpp_ads
