# 16. Your secrets

## The token

The GitHub token stands in `token.txt`. With it Golem fetches tasks and updates, and sends reports.

- It only ever goes to api.github.com, sealed.
- It never stands in a report, on a photo or in a chat. If something looks like a token in a report, it's turned into stars.
- Never send it to anybody, and never type it into a chat, also not to Claude.
- The file can't be copied, moved or searched, so it doesn't end up under another name.

**On a pendrive of Golem's own** (chapter 17) it's locked with a password of yours, and there's no `token.txt`.

- `update`, `task`, `report` and `photo` ask for the password, once. Then it's open until you restart.
- Tasks and updates don't come by themselves. `auto on` asks for the password, and lets them come until the next restart.
- When a room opens, Golem forgets the token, and nothing goes to GitHub until a restart. A virus that got out could be watching your keys.
- Nobody can bring the password back. If you forget it: make a new token on github.com, then `token new`.

| Command | What it does |
|---|---|
| `token` | is it open or locked? |
| `token close` | close it now |
| `token password` | another password |
| `token new` | another token |

Three or four words that don't belong together are better than one hard word. Type it only on the laptop, never into a chat.

**If the spider writes TOKEN NEEDED:** GitHub doesn't take it any more. Make a new one on github.com, and put it in: `edit token.txt`, only the token in one line, Ctrl+S. On a pendrive of Golem's own: `token new`.
**If somebody else may have seen it:** delete it on github.com at once. Then it's worth nothing. After that make a new one.

## Wi-Fi

Passwords aren't kept, only keys made out of them, on this disk alone (or on Golem's own pendrive, not locked). On photos that a task takes, the networks are called "network 1", "network 2".

## Is it really GitHub?

Before every seal Golem checks that it really talks to GitHub. If it can't be sure, nothing is sent.

## Photos

No photo is taken while your token or a private text stands on the screen. `clear`, and then it works again.
The words inside the eye show names of files and websites. They can be on a photo that a task sends. To leave them out: SETTINGS, UPDATES, RECORD, "On photos".

## What isn't protected

The disk isn't locked. Whoever has the laptop, or a backup with your token in it, can read everything. On a pendrive of Golem's own only the token is locked.
