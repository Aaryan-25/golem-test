# 9. Internet

There are two ways: Wi-Fi, or a phone on the USB cable. If a phone gives internet, that one is used; else Wi-Fi.

## Join a Wi-Fi network

1. SIMPLE TRICK, WIFI. Or type `wifi`, Enter.
2. It listens for about ten seconds. Then the networks stand there, the strongest first.
3. Go to yours, Enter.
4. Type its password. You see stars; Tab shows the letters. Enter.
5. After about fifteen seconds JOINED stands beside it.

It's remembered. From then on the laptop joins it by itself: a few seconds after every start, and again when the network was gone and comes back.

| Key on the page WI-FI | What it does |
|---|---|
| up, down | another line |
| Enter or right | join; on a remembered one without asking for the password |
| Tab, while you type the password | show or hide the letters |
| Delete | forget this network. It asks, and only y does it |
| Esc or left | back |
| any key, while it listens or joins | stop that |

| What stands beside a name | What it means |
|---|---|
| JOINED | you're in it |
| remembered | Enter joins it |
| remembered, not heard | it isn't around now |
| needs its password | a new one |
| can't be joined | an open one, or a company's. Golem only joins networks with a WPA2 password |
| strong, good, weak, very weak | how well it's heard |

Below the networks stand **Look again**, and **Wi-Fi off** or **Wi-Fi on**.

## If it doesn't work

| It says | What to do |
|---|---|
| the remembered password wasn't accepted | was it changed? Delete, y, then join it again |
| a Wi-Fi password has at least 8 letters | type all of it |
| no networks heard | Look again. Is the box on? |
| none of the remembered networks let us in | go closer, or take another one |
| it can't be joined | use the phone |
| the PC stopped in the middle of joining three times | it waits a few minutes and then tries by itself. `wifi on` tries now |

**It stays joined:** Golem answers the network's box all the time, also while you write or a room is open. If the network goes away, Lantern turns black at once, and Golem joins again by itself as soon as it's back.

## The same with commands

| Command | What it does |
|---|---|
| `wifi` | in Lantern the page; on the screen where you type: how it is |
| `wifi list` | everyone it hears |
| `wifi join` | choose one, and type the password |
| `wifi kept` | the remembered ones, at most eight |
| `wifi on` | join the loudest remembered one |
| `wifi off` | leave it, until you join again, or until the next start |
| `wifi forget NAME` | forget one |
| `wifi forget` | forget all. It asks |
| `wifi again` | forget that the PC stopped in the middle of joining, so it doesn't wait before it tries |

## Internet through the phone

1. Put the phone on the USB cable.
2. On the phone, switch on USB tethering (Android: Settings, hotspot and tethering).
3. That's all. `net` says whether it works.

**If it doesn't:** switch USB tethering off and on again. Some phones switch it off each time the cable is pulled.

## Is the internet there?

- Lantern is white while it is.
- `net` goes the way step by step, and says where it stops.
- `net example.com` tries that website.

| `net` stops at | What it means |
|---|---|
| no phone found, and Wi-Fi isn't joined | nothing to go out by. Join one, or plug the phone in |
| the phone doesn't answer | switch USB tethering off and on |
| nobody gave us an address | the box or the phone doesn't let you in. Restart it |
| this name wasn't found | is the name spelled right? Else the network has no internet itself |
| no connection | that website is down, or blocked |

## Websites

Golem has no browser of its own. MANTLE OF LIES, NEW ROOM, BROWSER opens one, with pictures and a mouse, in a room of its own (chapter 14). The first time its disk is fetched, 47 MB.
