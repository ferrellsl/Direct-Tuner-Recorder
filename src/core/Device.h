/*
 *  Copyright (C) 2026 Stephen Ferrell
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSE.md for more information.
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace dt
{

struct DeviceInfo
{
  std::string id;
  std::string model;
  std::string friendlyName;
  std::string firmware;
  std::string baseUrl;
  std::string lineupUrl;
  std::string auth; // never log this
  int tunerCount = 0;
};

// GT Media Tuner (the HDTV Mate stick's Windows service, or the X1 app): one tuner that streams
// every channel on its frequency, ATSC 3.0 only, no SiliconDust guide.
bool IsGtMedia(const DeviceInfo& device);
// How many ATSC 3.0 channels the device can receive at once when that's fewer than its tuners
// (0 = every tuner). Models not known here are learned when they first refuse one.
int KnownAtsc3Tuners(const DeviceInfo& device);

// One device's way to receive a channel.
struct ChannelSource
{
  std::string deviceId;
  std::string url;
  uint32_t freqKhz = 0; // when the device reports it (GT Media): channels on it share a tuner
};

struct Channel
{
  int uid = 0; // stable across restarts: see ChannelUid()
  std::string guideNumber;
  std::string name;
  std::string url;                      // the first source's
  std::vector<ChannelSource> sources;   // every device that has this channel, preferred first
  std::string videoCodec;
  std::string audioCodec;
  std::string icon;
  int major = 0;
  int minor = 0;
  bool hd = false;
  bool drm = false;
  bool atsc3 = false; // HEVC/AC-4 (or flagged by GT Media Tuner): needs an ATSC 3.0 tuner
};

struct TunerUse
{
  std::string resource;
  std::string channel; // empty when the tuner is idle
  std::string targetIp;
  int signalStrength = 0;
  int signalQuality = 0;
  int symbolQuality = 0;
};

// "103.1" gives 1030001. Timers and recordings keep this, so it must never change.
int ChannelUid(const std::string& guideNumber, int* major = nullptr, int* minor = nullptr);

bool FetchDevice(const std::string& host, DeviceInfo& out);
bool ParseLineup(const std::string& json, bool hideDrm, std::vector<Channel>& out);
bool FetchLineup(const DeviceInfo& device, bool hideDrm, std::vector<Channel>& out);
bool FetchTunerStatus(const DeviceInfo& device, std::vector<TunerUse>& out);

// Channels with the same number on several devices become one channel with several sources, in
// device order. The first device to list a channel names it.
std::vector<Channel> MergeLineups(const std::vector<std::vector<Channel>>& lineups);

// Every tuner: the manual addresses (separated by commas or spaces), and whatever answers the
// discovery broadcast. HDHomeRuns come first. Fills in error text for the user when none.
bool FindDevices(const std::string& manualHosts, std::vector<DeviceInfo>& out, std::string& error);
// The first of FindDevices().
bool FindDevice(const std::string& manualHost, DeviceInfo& out, std::string& error);

} // namespace dt
