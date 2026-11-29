# Direct Tuner Recorder

A background recording service for **SiliconDust HDHomeRun** and **GTMEDIA ATSC 3.0** tuners, used with the Kodi add-on
[Direct Tuner PVR](https://github.com/ferrellsl/Direct-Tuner-PVR). It records whether or not Kodi is
running, and every Kodi in the house shares its timers, recordings and tuners. You don't need NextPVR or
a SiliconDust DVR subscription.

> **HDHomeRun and GT Media tuners.** It uses every one on your network as one pool (new in 1.1.0).
> GTMEDIA's X1 and HDTV Mate need GT Media Tuner, coming soon as a separate download.
>
> **Install it on one computer only.** Pick one computer that's usually on, such as a home server or
> desktop. Every Kodi on your network uses that one recorder; don't install it on the others.

**This is a pre-release for testing.** Please [report problems](#reporting-a-problem).

## What it does

- **Records with Kodi closed.** Timers run on the recorder's computer, and it wakes that computer from
  sleep in time to record.
- **One DVR for the whole house.** Schedule a show on any Kodi and every Kodi sees the timer. Every Kodi
  can play every recording, even while it's still recording.
- **Shares the tuners fairly.** Live TV on every Kodi goes through the recorder, so it knows who's using
  each tuner. Two people watching the same channel share one tuner, and a recording can take a tuner back
  from live TV so a show isn't missed when every tuner is in use.
- **Uses every tuner you have.** Several HDHomeRuns and GTMEDIA tuners work together. A channel that
  more than one tuner receives can record from whichever is free, a GT Media tuner records several
  channels on its frequency at once, and timers are only marked as conflicts when no tuner can take them.
  See [More than one tuner](https://github.com/ferrellsl/Direct-Tuner-PVR#more-than-one-tuner).

There's no window or web page to learn. You schedule, watch and delete in Kodi as usual, and the
recorder does the work in the background.

## What you need

- One or more tuners on your network: SiliconDust HDHomeRun (any model), and/or a GTMEDIA ATSC 3.0
  tuner (the HDTV Converter X1, or the HDTV Mate USB stick) running GT Media Tuner.
- One computer to run the recorder, ideally one that's usually on:
  - **Windows 10 or 11, 64-bit.** It can be asleep: the recorder wakes it to record.
  - **Linux, x86_64,** such as Ubuntu 22.04 or later or Debian 12. The Linux version is untested; see
    [Linux](#linux).
- [Direct Tuner PVR](https://github.com/ferrellsl/Direct-Tuner-PVR) 21.2.0 or later in each Kodi
  (the add-on doesn't need 21.3.0 to use GT Media tuners through the recorder). It's
  also included in the [AC-4 build of Kodi](https://github.com/ferrellsl/kodi-ac4/releases).
- Enough disk space for recordings. An hour of HD is about 3 to 7 GB.

## Install

On the one computer that will record. For Linux, see [Linux](#linux) instead.

1. Download `DirectTunerRecorder-1.1.0-setup.exe` from the
   [Releases page](https://github.com/ferrellsl/Direct-Tuner-Recorder/releases) and run it.
2. **Recordings folder:** choose where recordings go. The default is
   `C:\Users\Public\Videos\Kodi Recordings`. A local drive is simplest; a network share such as
   `\\nas\TV` also works.
3. **Network folder account:** only asked if you chose a network share. Enter a Windows account that
   can write to the share, usually your own, and its password. Windows stores the password for the
   service; the recorder never sees it again.
4. **Guide:** optionally choose an XMLTV guide file, for example one made by
   [OneGuide](https://github.com/ferrellsl/OneGuide). Leave it empty to use the tuner's own guide,
   which covers about 2 days.

The installer starts the recorder right away and sets it to start with Windows. It also:

- Allows the recorder through Windows Firewall on port 8866, from your local network only.
- Turns on wake timers in the current power plan, so the recorder can wake the computer to record.

## Linux

**The Linux version hasn't been tested yet.** It's the same program as on Windows, built for Linux,
and it has only been checked to start, find a tuner and load the guide. Please
[report](#reporting-a-problem) how it works for you.

**Debian, Ubuntu and related distributions** (Ubuntu 22.04 or later, Debian 12 or later): download
`directtuner-recorder_1.1.0_amd64.deb` from the
[Releases page](https://github.com/ferrellsl/Direct-Tuner-Recorder/releases) and install it:

```
sudo apt install ./directtuner-recorder_1.1.0_amd64.deb
```

That installs `/usr/bin/directtuner-recorder`, creates a `directtuner` system user for it to run as, and
starts the `directtuner-recorder` service, which also starts at boot. Settings, timers and the log are in
`/var/lib/directtuner-recorder`, and recordings go in `/var/lib/directtuner-recorder/recordings` until
you change it.

To change the settings, edit `/var/lib/directtuner-recorder/recorder.json` (see [Settings](#settings))
and restart the service:

```
sudo systemctl restart directtuner-recorder
```

If you choose another recordings folder, the `directtuner` user must be able to write to it, for
example `sudo chown directtuner:directtuner /srv/tv`. A network share must be mounted by the system,
such as in `/etc/fstab`.

**Other distributions:** `directtuner-recorder-1.1.0-linux-x86_64.tar.gz` holds the same program and
its systemd unit. It needs glibc 2.35 or later and libcurl. Create the user and the
`/var/lib/directtuner-recorder` folder yourself, or edit the unit to suit.

Kodi on other computers reaches the recorder on port 8866, TCP and UDP. If the computer has a
firewall, allow that port from your local network, for example `sudo ufw allow from 192.168.1.0/24 to
any port 8866`.

On Linux the recorder doesn't set wake timers or keep the computer awake, so turn off automatic sleep
on that computer. The log is `/var/lib/directtuner-recorder/recorder.log`, and
`journalctl -u directtuner-recorder` shows the same.

To uninstall: `sudo apt remove directtuner-recorder`. Recordings, settings and timers are kept.

## Connect Kodi

Nothing to do in most homes. Each Kodi with Direct Tuner PVR 21.2.0 or later finds the recorder by
itself the next time Kodi starts, and shows a notice that it's using it. Timers that Kodi had move to
the recorder automatically.

If a Kodi doesn't find it, for example because it's on another subnet: in Kodi, go to **Add-ons** >
**My add-ons** > **PVR clients** > **Direct Tuner PVR** > **Configure**, set **Direct Tuner Recorder**
to **Use this address**, and enter the recorder computer's IP address, such as `192.168.1.20`.

To stop a Kodi from using the recorder, set that option to **Don't use one**. That Kodi then records on
its own again, only while it's open.

## Check that it's working

- **The log:** Start menu > **Direct Tuner Recorder** > **Recorder log**. It shows the tuner it found,
  the guide it loaded, and every recording, live TV session and wake timer.
- **In a browser:** open `http://<recorder computer>:8866/api/info`. It shows the recorder's version,
  tuner and recordings folder, and how many recordings and tuners are in use.
- **In Windows:** the service is called **Direct Tuner Recorder** in Services.

## Settings

The installer writes the settings to `C:\ProgramData\Direct Tuner Recorder\recorder.json`. Start menu >
**Direct Tuner Recorder** > **Recorder settings** shows them. To change them, open the file in Notepad
run as administrator, or simply run the installer again, which asks for the folder and guide file. Restart
the service in Services after editing the file.

| Setting | What it does |
|---|---|
| `recordingsFolder` | Where recordings are saved. |
| `guideFile` | An optional XMLTV guide file. It's used for every channel it covers, and the tuner's guide fills in the rest. ATSC 3.0 channels numbered 100 and up also match that number minus 100. |
| `tunerAddress` | Tuner addresses, only for ones that aren't found automatically (for example on another subnet). Separate several with commas; use `address:5004` for a GT Media tuner. Tuners found automatically are still used. |
| `hideCopyProtected` | Hides DRM channels, which can't play. Default `true`. |
| `port` | The port Kodi connects to. Default `8866`. If you change it, enter `address:port` in each Kodi. |
| `allowNetwork` | `false` lets only Kodi on the same computer use the recorder. Default `true`. |

Timers, the log and the recorded-episode history are kept in the same folder.

## Recordings

Each recording is a `.ts` file with a `.json` file of the same name beside it, in a folder named after
the show. The `.ts` files play in any video player.

Recordings that a Kodi made on its own before you installed the recorder stay where they were. To see
them in Kodi again, move their `.ts` and `.json` files into the recorder's recordings folder.

## Update or uninstall

To update, run the new installer. It keeps your settings, timers and recordings.

To uninstall, use **Apps** in Windows Settings. It removes the service and its firewall rules. Your
recordings, settings and timers stay where they are.

## Known limits

- **HDHomeRun and GT Media tuners only.** Other tuners aren't supported.
- **GT Media tuners receive ATSC 3.0 only,** and the HDTV Mate stick is untested so far.
- **One recorder per tuner.** Two recorders using the same tuner would compete for it, like two
  separate DVRs.
- **The Linux version is untested,** and doesn't wake or keep the computer awake. See [Linux](#linux).
- **Copy-protected (DRM) channels** can't be recorded or played.
- **AC-4 sound** on ATSC 3.0 channels needs the [AC-4 build of Kodi](https://github.com/ferrellsl/kodi-ac4/releases).
  The recorder saves the sound either way.
- **The wake timer** needs the computer's firmware to support waking from sleep, which most do. It
  can't wake a computer that's shut down.
- **The first time a Kodi connects,** its pending timers move to the recorder, but its list of
  already-recorded episodes doesn't, so a "new episodes only" series may record one repeat.

## Reporting a problem

Please [open an issue](https://github.com/ferrellsl/Direct-Tuner-Recorder/issues) with what you did,
what you expected and what happened, and the relevant part of `recorder.log`. The log doesn't
contain your tuner's DeviceAuth code or any passwords, but check it for anything else you'd rather keep
private, such as folder names, before sharing it.

## Build from source

You need Visual Studio 2022 with C++, CMake, Ninja, and Inno Setup 6 for the installer.

```
powershell tools\build.ps1 -Installer
```

The program is `build\DirectTunerRecorder.exe` and the installer goes in `dist`. To try it without
installing, run `DirectTunerRecorder.exe --console --data <folder>`, which runs it in the window and
keeps its settings and log in that folder.

On Linux, with cmake, ninja-build, g++ and libcurl4-openssl-dev installed, `bash tools/package-deb.sh`
builds the `.deb` and the `.tar.gz` in `dist`.

`src/core` is shared with [Direct Tuner PVR](https://github.com/ferrellsl/Direct-Tuner-PVR) and has no
Kodi code in it; `src/service` is the recorder itself.

## License and credits

GPL-2.0-or-later. See [LICENSE.md](LICENSE.md).

Direct Tuner Recorder is an independent project. It isn't affiliated with or endorsed by SiliconDust,
Team Kodi or NextPVR. HDHomeRun is a trademark of SiliconDust USA Inc., and Kodi is a trademark of the
XBMC Foundation.
