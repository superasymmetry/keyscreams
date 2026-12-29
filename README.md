# Keyscreams

## Motivation

This is a fun piece of code on my computer inspired by [this talk by Brendan Gregg](https://www.youtube.com/watch?v=GsMs3n8CB6g), where he configured his keyboard to fire gunshot sounds when typing.

If you're using Linux, you can install this and use it to configure any sound that you want when you type on your keyboard.

## How?

I have approximately 100 lines of main code, using an `epoll()` loop to read keyboard events from `/dev/input/eventX`, and play an audio file when detecting an event.

## Install

```
curl -fsSL https://raw.githubusercontent.com/superasymmetry/keyscreams/main/setup.sh | sh
```

## Configurations

You can run `keyscreams <something>` to edit a configuration. The options include:

| Command | Purpose |
|---|---|
| keyscreams <path/to/sound.wav> | Edit the path to your audio file |
| keyscreams --start | Start this thing |
| keyscreams --stop | Stop this thing |
| keyscreams --enable | Start automatically at login |
| keyscreams --disable | Stop and disable startup at login |
| keyscreams --help | help |
