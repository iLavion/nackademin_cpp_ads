# Improvements after testing

Stuff i changed after testing, with a quick reason why:

| #   | Before                                               | Change                                                            | Why                                                                                    |
| --- | ---------------------------------------------------- | ----------------------------------------------------------------- | -------------------------------------------------------------------------------------- |
| 1   | Selector kept campaign indices after a delete        | Reset the selector when campaigns change or a customer is removed | Otherwise a stale index could pick the wrong campaign                                  |
| 2   | Campaigns needed a message at creation               | Allow 0 messages and skip the campaign until one is added         | Create the campaign first, add messages on its screen                                  |
| 3   | Empty campaigns showed a real quota                  | Show `0q`                                                         | The old quota was misleading                                                           |
| 4   | Exit hung after main                                 | Restore the terminal, then `_Exit(0)`                             | cpp-terminal's static teardown deadlocks                                               |
| 5   | Billboard owned ad selection in `next_ad`            | Moved selection to `select_next` and recorded views there         | Billboard, manual next, and simulate all count the same way                            |
| 6   | No tests in the repo (i forgot it was a requirement) | Added domain, selection, and session tests (25 checks)            | Covers each part separately and is easy to extend cause it aint a monolithic main file |

> I tested broken json, missing fields, bad weight/time, empty messages, zero-message campaigns, one/two/dominant customers, simulate 100, reset, and exit.
