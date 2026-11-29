/*
 *  Copyright (C) 2026 Stephen Ferrell
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSE.md for more information.
 */

#include "Device.h"

#include "Common.h"
#include "Json.h"
#include "Net.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

namespace dt
{

int ChannelUid(const std::string& guideNumber, int* major, int* minor)
{
  int first = 0;
  int second = 0;
  if (std::sscanf(guideNumber.c_str(), "%d.%d", &first, &second) < 1 || first < 0 || second < 0)
    return 0;
  if (major)
    *major = first;
  if (minor)
    *minor = second;
  return first * 10000 + second;
}

bool FetchDevice(const std::string& host, DeviceInfo& out)
{
  std::string base = host;
  if (base.rfind("http://", 0) != 0)
    base = "http://" + base;
  while (!base.empty() && base.back() == '/')
    base.pop_back();

  std::string body;
  int status = 0;
  if (!HttpGetText(base + "/discover.json", 4000, body, &status) || status != 200)
    return false;

  Json json;
  if (!Json::Parse(body, json) || !json.IsObject())
    return false;

  out.id = json["DeviceID"].AsString();
  out.model = json["ModelNumber"].AsString();
  out.friendlyName = json["FriendlyName"].AsString();
  out.firmware = json["FirmwareVersion"].AsString();
  out.baseUrl = json["BaseURL"].AsString(base);
  out.lineupUrl = json["LineupURL"].AsString(out.baseUrl + "/lineup.json");
  out.auth = json["DeviceAuth"].AsString();
  out.tunerCount = json["TunerCount"].AsInt();
  if (IsGtMedia(out))
    out.auth.clear();   // not a SiliconDust device: its guide comes from XMLTV
  return out.tunerCount > 0;
}

bool IsGtMedia(const DeviceInfo& device)
{
  return device.model.rfind("GTMEDIA", 0) == 0;
}

int KnownAtsc3Tuners(const DeviceInfo& device)
{
  // HDHomeRun CONNECT 4K: 4 tuners, ATSC 3.0 on 2 of them (measured: a third 3.0 channel gets
  // error 805 with two tuners free).
  if (device.model == "HDHR5-4K")
    return 2;
  return 0;
}

bool ParseLineup(const std::string& text, bool hideDrm, std::vector<Channel>& out)
{
  Json json;
  if (!Json::Parse(text, json) || !json.IsArray())
    return false;

  out.clear();
  std::set<int> seen;
  for (const Json& item : json.Items())
  {
    Channel channel;
    channel.guideNumber = item["GuideNumber"].AsString();
    channel.name = item["GuideName"].AsString();
    channel.url = item["URL"].AsString();
    channel.videoCodec = item["VideoCodec"].AsString();
    channel.audioCodec = item["AudioCodec"].AsString();
    channel.hd = item["HD"].AsBool();
    channel.drm = item["DRM"].AsBool();
    channel.atsc3 = item["ATSC3"].AsBool() || channel.videoCodec == "HEVC" || channel.audioCodec == "AC4";
    channel.uid = ChannelUid(channel.guideNumber, &channel.major, &channel.minor);
    // Not in an HDHomeRun lineup; GT Media Tuner adds it (Hz).
    const long long hz = item["Frequency"].AsInt64();
    channel.sources = {{"", channel.url, hz > 0 ? static_cast<uint32_t>(hz / 1000) : 0u}};

    // The real lineup has an entry with no URL, which can't be tuned.
    if (channel.uid == 0 || channel.url.empty() || (channel.drm && hideDrm))
      continue;
    if (!seen.insert(channel.uid).second)
      continue;
    out.push_back(std::move(channel));
  }
  return true;
}

bool FetchLineup(const DeviceInfo& device, bool hideDrm, std::vector<Channel>& out)
{
  std::string body;
  int status = 0;
  if (!HttpGetText(device.lineupUrl, 8000, body, &status) || status != 200)
    return false;
  if (!ParseLineup(body, hideDrm, out))
    return false;
  for (Channel& channel : out)
    for (ChannelSource& source : channel.sources)
      source.deviceId = device.id;
  return true;
}

std::vector<Channel> MergeLineups(const std::vector<std::vector<Channel>>& lineups)
{
  std::vector<Channel> out;
  std::map<int, size_t> byUid;
  for (const std::vector<Channel>& lineup : lineups)
  {
    for (const Channel& channel : lineup)
    {
      const auto found = byUid.find(channel.uid);
      if (found == byUid.end())
      {
        byUid[channel.uid] = out.size();
        out.push_back(channel);
        continue;
      }
      Channel& merged = out[found->second];
      merged.sources.insert(merged.sources.end(), channel.sources.begin(), channel.sources.end());
    }
  }
  std::sort(out.begin(), out.end(), [](const Channel& a, const Channel& b) { return a.uid < b.uid; });
  return out;
}

bool FetchTunerStatus(const DeviceInfo& device, std::vector<TunerUse>& out)
{
  std::string body;
  int status = 0;
  if (!HttpGetText(device.baseUrl + "/status.json", 3000, body, &status) || status != 200)
    return false;

  Json json;
  if (!Json::Parse(body, json) || !json.IsArray())
    return false;

  out.clear();
  for (const Json& item : json.Items())
  {
    TunerUse use;
    use.resource = item["Resource"].AsString();
    if (use.resource.rfind("tuner", 0) != 0)
      continue;
    use.channel = item["VctNumber"].AsString();
    use.targetIp = item["TargetIP"].AsString();
    use.signalStrength = item["SignalStrengthPercent"].AsInt();
    use.signalQuality = item["SignalQualityPercent"].AsInt();
    use.symbolQuality = item["SymbolQualityPercent"].AsInt();
    out.push_back(std::move(use));
  }
  return true;
}

namespace
{

std::vector<std::string> SplitHosts(const std::string& text)
{
  std::vector<std::string> hosts;
  std::string current;
  for (const char c : text + ",")
  {
    if (c == ',' || c == ';' || c == ' ' || c == '\t')
    {
      if (!current.empty())
        hosts.push_back(current);
      current.clear();
    }
    else
    {
      current.push_back(c);
    }
  }
  return hosts;
}

// A manual address with no port: port 80 (HDHomeRun), then 5004 (GT Media Tuner's own port, the
// only one the X1 app can use).
bool FetchManual(const std::string& host, DeviceInfo& out)
{
  if (FetchDevice(host, out))
    return true;
  const std::string bare = host.rfind("http://", 0) == 0 ? host.substr(7) : host;
  return bare.find(':') == std::string::npos && FetchDevice(bare + ":5004", out);
}

} // namespace

bool FindDevices(const std::string& manualHosts, std::vector<DeviceInfo>& out, std::string& error)
{
  out.clear();
  std::set<std::string> ids;
  const auto add = [&](const DeviceInfo& device) {
    if (!device.id.empty() && ids.insert(device.id).second)
      out.push_back(device);
  };

  const std::vector<std::string> manual = SplitHosts(manualHosts);
  for (const std::string& host : manual)
  {
    DeviceInfo device;
    if (FetchManual(host, device))
      add(device);
    else
      Log(LogLevel::Warning, "No tuner answered at the manual address %s", host.c_str());
  }
  for (const std::string& host : DiscoverDevices(1200))
  {
    DeviceInfo device;
    if (FetchDevice(host, device))
      add(device);
  }

  // HDHomeRuns first: they name the channels, carry the SiliconDust guide and take every channel.
  std::stable_sort(out.begin(), out.end(), [](const DeviceInfo& a, const DeviceInfo& b) {
    return !IsGtMedia(a) && IsGtMedia(b);
  });
  if (!out.empty())
    return true;
  error = manual.empty()
              ? "No tuner found on the network (HDHomeRun or GT Media). If yours is on another "
                "subnet, enter its IP address in the add-on settings."
              : "No tuner found, including at " + manualHosts + ".";
  return false;
}

bool FindDevice(const std::string& manualHost, DeviceInfo& out, std::string& error)
{
  std::vector<DeviceInfo> devices;
  if (!FindDevices(manualHost, devices, error))
    return false;
  out = devices.front();
  return true;
}

} // namespace dt
