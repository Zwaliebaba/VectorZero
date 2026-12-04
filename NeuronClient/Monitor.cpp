#include "pch.h"

#include "Monitor.h"

#include <setupapi.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#pragma comment(lib, "setupapi.lib")

namespace NeuronClient
{

namespace
{

struct DeviceInfoListCloser
{
  void operator()(void* _list) const noexcept
  {
    SetupDiDestroyDeviceInfoList(_list);
  }
};
using DeviceInfoList = std::unique_ptr<void, DeviceInfoListCloser>;

struct RegistryKeyCloser
{
  void operator()(HKEY _key) const noexcept
  {
    RegCloseKey(_key);
  }
};
using RegistryKey = std::unique_ptr<std::remove_pointer_t<HKEY>, RegistryKeyCloser>;

/// The device interface path of the monitor shown on the GDI display _gdiName (\\.\DISPLAY1), from
/// the active display paths. A display mirrored to two monitors gives the first.
[[nodiscard]] std::optional<std::wstring> MonitorDevicePath(std::wstring_view _gdiName)
{
  std::vector<DISPLAYCONFIG_PATH_INFO> paths;
  std::vector<DISPLAYCONFIG_MODE_INFO> modes;
  LONG result = ERROR_INSUFFICIENT_BUFFER;
  while (result == ERROR_INSUFFICIENT_BUFFER)
  {
    UINT32 pathCount = 0;
    UINT32 modeCount = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &pathCount, &modeCount) != ERROR_SUCCESS)
    {
      return std::nullopt;
    }
    paths.resize(pathCount);
    modes.resize(modeCount);
    result = QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &pathCount, paths.data(), &modeCount, modes.data(), nullptr);
    paths.resize(pathCount);
  }
  if (result != ERROR_SUCCESS)
  {
    return std::nullopt;
  }

  for (const DISPLAYCONFIG_PATH_INFO& path : paths)
  {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME source = {.header = {.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,
                                                          .size = sizeof(DISPLAYCONFIG_SOURCE_DEVICE_NAME),
                                                          .adapterId = path.sourceInfo.adapterId,
                                                          .id = path.sourceInfo.id}};
    if (DisplayConfigGetDeviceInfo(&source.header) != ERROR_SUCCESS || _gdiName != std::wstring_view(source.viewGdiDeviceName))
    {
      continue;
    }

    DISPLAYCONFIG_TARGET_DEVICE_NAME target = {.header = {.type = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,
                                                          .size = sizeof(DISPLAYCONFIG_TARGET_DEVICE_NAME),
                                                          .adapterId = path.targetInfo.adapterId,
                                                          .id = path.targetInfo.id}};
    if (DisplayConfigGetDeviceInfo(&target.header) == ERROR_SUCCESS && target.monitorDevicePath[0] != L'\0')
    {
      return std::wstring(target.monitorDevicePath);
    }
  }
  return std::nullopt;
}

/// The EDID the monitor's driver stored under its device key.
[[nodiscard]] std::optional<std::vector<std::byte>> ReadEdid(const std::wstring& _devicePath)
{
  const DeviceInfoList list(SetupDiCreateDeviceInfoList(nullptr, nullptr));
  if (list.get() == INVALID_HANDLE_VALUE)
  {
    return std::nullopt;
  }

  SP_DEVICE_INTERFACE_DATA deviceInterface = {};
  deviceInterface.cbSize = sizeof(deviceInterface);
  if (SetupDiOpenDeviceInterfaceW(list.get(), _devicePath.c_str(), 0, &deviceInterface) == FALSE)
  {
    return std::nullopt;
  }

  // Asked for no detail, this fails for want of a buffer, and fills in the device on the way.
  SP_DEVINFO_DATA device = {};
  device.cbSize = sizeof(device);
  if (SetupDiGetDeviceInterfaceDetailW(list.get(), &deviceInterface, nullptr, 0, nullptr, &device) == FALSE &&
      GetLastError() != ERROR_INSUFFICIENT_BUFFER)
  {
    return std::nullopt;
  }

  const HKEY rawKey = SetupDiOpenDevRegKey(list.get(), &device, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
  if (rawKey == nullptr || rawKey == static_cast<HKEY>(INVALID_HANDLE_VALUE))
  {
    return std::nullopt;
  }
  const RegistryKey key(rawKey);

  DWORD bytes = 0;
  if (RegQueryValueExW(key.get(), L"EDID", nullptr, nullptr, nullptr, &bytes) != ERROR_SUCCESS || bytes == 0)
  {
    return std::nullopt;
  }
  std::vector<std::byte> edid(bytes);
  if (RegQueryValueExW(key.get(), L"EDID", nullptr, nullptr, reinterpret_cast<BYTE*>(edid.data()), &bytes) != ERROR_SUCCESS)
  {
    return std::nullopt;
  }
  edid.resize(bytes);
  return edid;
}

} // namespace

std::optional<EdidSize> MonitorSize(HMONITOR _monitor)
{
  MONITORINFOEXW info = {};
  info.cbSize = sizeof(info);
  if (_monitor == nullptr || GetMonitorInfoW(_monitor, &info) == FALSE)
  {
    return std::nullopt;
  }
  const std::optional<std::wstring> path = MonitorDevicePath(info.szDevice);
  if (!path.has_value())
  {
    return std::nullopt;
  }
  const std::optional<std::vector<std::byte>> edid = ReadEdid(*path);
  if (!edid.has_value())
  {
    return std::nullopt;
  }
  return ParseEdidSize(*edid);
}

ScreenMetrics MonitorMetrics(HMONITOR _monitor, float _dpiScale)
{
  MONITORINFO info = {};
  info.cbSize = sizeof(info);
  if (_monitor == nullptr || GetMonitorInfoW(_monitor, &info) == FALSE)
  {
    return MetricsFor(std::nullopt, 0, 0, _dpiScale);
  }
  const auto widthPixels = static_cast<std::uint32_t>(info.rcMonitor.right - info.rcMonitor.left);
  const auto heightPixels = static_cast<std::uint32_t>(info.rcMonitor.bottom - info.rcMonitor.top);
  return MetricsFor(MonitorSize(_monitor), widthPixels, heightPixels, _dpiScale);
}

} // namespace NeuronClient
