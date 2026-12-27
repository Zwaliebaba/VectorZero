#include "pch.h"

#include "BaseModel.h"
#include "Cues.h"
#include "EventRail.h"
#include "Input.h"
#include "LaunchOptions.h"
#include "RunFile.h"
#include "Settings.h"
#include "SettingsPage.h"
#include "SimTime.h"
#include "Soundscape.h"
#include "SystemBench.h"
#include "SystemScreen.h"
#include "TopBar.h"
#include "Ui.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::AlertCue;
using GameApp::ControlCue;
using GameApp::CueCard;
using GameApp::CueFrame;
using GameApp::CuePlay;

namespace GameAppTests
{

namespace
{

/// A folder of the test's own, emptied: tests run side by side, each in its own folder (AGENTS.md section 3).
[[nodiscard]] std::filesystem::path FolderFor(std::wstring_view _test)
{
  const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroSettingsTests" / std::wstring(_test);
  std::filesystem::remove_all(folder);
  std::filesystem::create_directories(folder);
  return folder;
}

void WriteText(const std::filesystem::path& _path, std::string_view _text)
{
  std::ofstream file(_path, std::ios::binary | std::ios::trunc);
  file.write(_text.data(), static_cast<std::streamsize>(_text.size()));
}

[[nodiscard]] std::string ReadText(const std::filesystem::path& _path)
{
  std::ifstream file(_path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

[[nodiscard]] NeuronClient::InputEvent TapEvent(NeuronClient::Point _point)
{
  NeuronClient::InputEvent tap;
  tap.kind = NeuronClient::InputKind::Tap;
  tap.position = _point;
  return tap;
}

[[nodiscard]] NeuronClient::InputEvent KeyEvent(NeuronClient::Key _key)
{
  NeuronClient::InputEvent key;
  key.kind = NeuronClient::InputKind::KeyDown;
  key.key = _key;
  return key;
}

/// The middle of a control drawn on the last frame.
[[nodiscard]] NeuronClient::Point CenterOf(const SystemBench& _bench, NeuronClient::WidgetId _control)
{
  const std::optional<NeuronClient::Rect> drawn = _bench.Interface().TargetRect(_control);
  Assert::IsTrue(drawn.has_value(), L"The control is drawn");
  return drawn.value_or(NeuronClient::Rect{}).Center();
}

/// The bench's screen with its Settings page opened from the gear's menu (D439).
void OpenSettings(SystemBench& _bench)
{
  static_cast<void>(_bench.Frame());
  const std::optional<NeuronClient::Rect> gear = _bench.screen.Bar().Layout().gear;
  Assert::IsTrue(gear.has_value(), L"The top bar has its gear");
  static_cast<void>(_bench.TapAt(gear.value_or(NeuronClient::Rect{}).Center()));
  Assert::IsFalse(_bench.screen.SettingsOpen(), L"The gear opens its menu, not the page");
  static_cast<void>(_bench.TapAt(CenterOf(_bench, GameApp::GAME_MENU_SETTINGS)));
  Assert::IsTrue(_bench.screen.SettingsOpen(), L"Settings opens the page");
}

/// How many interface cues _event plays, on its own frame and the thirty after it, read as Client::Redraw reads them.
[[nodiscard]] int Clicks(SystemBench& _bench, const NeuronClient::InputEvent& _event)
{
  GameApp::CueDirector cues;
  int clicks = 0;
  const auto hear = [&]
  {
    const NeuronClient::Ui& ui = _bench.Interface();
    clicks += cues.Frame({ui.Activations(), ui.SheetsOpened(), ui.TappedOrKeyed(), false, {}, true}).control.has_value() ? 1 : 0;
  };
  const std::vector<NeuronClient::InputEvent> input = {_event};
  static_cast<void>(_bench.Frame(input));
  hear();
  for (int frame = 0; frame < 30; ++frame)
  {
    static_cast<void>(_bench.Wait(16));
    hear();
  }
  return clicks;
}

} // namespace

// D329, D332: the settings kept by the device, in a file of their own.
TEST_CLASS(SettingsFileTests)
{
public:
  TEST_METHOD(AMissingFileIsTheDefaultsAndNoRefusal)
  {
    const GameApp::SettingsRead read = GameApp::ReadSettings(FolderFor(L"Missing") / GameApp::SETTINGS_FILE_NAME);
    Assert::IsTrue(read.settings == GameApp::Settings{});
    Assert::AreEqual(100, read.settings.musicPercent);
    Assert::AreEqual(100, read.settings.effectsPercent);
    Assert::AreEqual(100, read.settings.voicePercent);
    Assert::IsFalse(read.settings.muted);
    Assert::IsTrue(read.refusals.empty());
  }

  TEST_METHOD(WrittenTheSettingsReadBackAndTheFileIsTheirLines)
  {
    const std::filesystem::path file = FolderFor(L"Written") / L"Not yet made" / GameApp::SETTINGS_FILE_NAME;
    const GameApp::Settings settings{60, 25, true, 45};
    Assert::IsTrue(GameApp::WriteSettings(file, settings), L"Its folder is made where it is missing");
    Assert::AreEqual(std::string("MusicVolume 60\r\nEffectsVolume 25\r\nVoiceVolume 45\r\nMute on\r\n"), ReadText(file));
    const GameApp::SettingsRead read = GameApp::ReadSettings(file);
    Assert::IsTrue(read.settings == settings);
    Assert::IsTrue(read.refusals.empty());
    Assert::IsFalse(std::filesystem::exists(file.parent_path() / L"Settings.txt.new"), L"The file beside it is renamed over it");
  }

  TEST_METHOD(AFileKeptBeforeTheVoiceHadAVolumeLeavesItAtItsDefault)
  {
    // D361: the voice's line came after the file's first three; a file without it is whole, and refuses nothing.
    const std::filesystem::path file = FolderFor(L"BeforeTheVoice") / GameApp::SETTINGS_FILE_NAME;
    WriteText(file, "MusicVolume 60\r\nEffectsVolume 25\r\nMute off\r\n");
    const GameApp::SettingsRead read = GameApp::ReadSettings(file);
    Assert::IsTrue(read.settings == GameApp::Settings{60, 25, false, 100});
    Assert::IsTrue(read.refusals.empty());
    WriteText(file, "VoiceVolume 30\r\nVoiceVolume 70\r\nVoiceVolume 101\r\n");
    const GameApp::SettingsRead again = GameApp::ReadSettings(file);
    Assert::AreEqual(30, again.settings.voicePercent, L"Read as the other volumes are, the first standing");
    Assert::AreEqual(std::size_t{2}, again.refusals.size());
  }

  TEST_METHOD(EachBadLineIsRefusedAloneAndItsSettingKeepsItsDefault)
  {
    const std::filesystem::path file = FolderFor(L"Refused") / GameApp::SETTINGS_FILE_NAME;
    WriteText(file, "MusicVolume 101\r\nEffectsVolume 40\nVolume 3\r\nMute maybe\r\nEffectsVolume 10\r\n\r\nMusicVolume -1\r\n"
                    "MusicVolume 5x\r\n");
    const GameApp::SettingsRead read = GameApp::ReadSettings(file);
    Assert::AreEqual(100, read.settings.musicPercent, L"Over 100, under 0, or not a whole number: the default stands");
    Assert::AreEqual(40, read.settings.effectsPercent, L"The first of a setting given twice stands, with an LF alone");
    Assert::IsFalse(read.settings.muted);
    Assert::AreEqual(std::size_t{6}, read.refusals.size());
    Assert::IsTrue(read.refusals[0].starts_with(L"line 1, \"MusicVolume 101\""));
    Assert::IsTrue(read.refusals[1].find(L"no such setting") != std::wstring::npos);
    Assert::IsTrue(read.refusals[2].find(L"\"on\" or \"off\"") != std::wstring::npos);
    Assert::IsTrue(read.refusals[3].find(L"given again") != std::wstring::npos);
  }

  TEST_METHOD(AFileTooLargeIsRefusedWhole)
  {
    const std::filesystem::path file = FolderFor(L"Large") / GameApp::SETTINGS_FILE_NAME;
    WriteText(file, "MusicVolume 10\r\n" + std::string(GameApp::SETTINGS_FILE_MOST_BYTES, ' '));
    const GameApp::SettingsRead read = GameApp::ReadSettings(file);
    Assert::AreEqual(100, read.settings.musicPercent);
    Assert::AreEqual(std::size_t{1}, read.refusals.size());
  }

  TEST_METHOD(ABusIsTheSquareOfItsShareAndSilentMuted)
  {
    Assert::AreEqual(1.0f, GameApp::BusVolume(100, false));
    Assert::AreEqual(0.25f, GameApp::BusVolume(50, false));
    Assert::AreEqual(-12.04, 20.0 * std::log10(static_cast<double>(GameApp::BusVolume(50, false))), 0.01, L"-12 dB at the middle");
    Assert::AreEqual(0.0f, GameApp::BusVolume(0, false));
    Assert::AreEqual(0.0f, GameApp::BusVolume(100, true));
    Assert::AreEqual(1.0f, GameApp::BusVolume(150, false), L"Clamped");
  }

  TEST_METHOD(TheFileIsByTheDeviceBesideTheRunsAndNeverInOne)
  {
    const std::filesystem::path local = L"C:\\Users\\Player\\AppData\\Local";
    const std::filesystem::path file = GameApp::DefaultSettingsFile(local);
    Assert::AreEqual((local / L"VectorZero" / L"Settings.txt").wstring(), file.wstring());
    Assert::AreEqual(GameApp::DefaultFirstWeekFolder(local).parent_path().wstring(), file.parent_path().wstring(),
                     L"Beside the first week's folder, not in it");
  }

  TEST_METHOD(TheRunsSaveIsTheSameBytesWithTheSettingsBesideIt)
  {
    // The save does not hold the settings, and writing them touches no file of the run.
    GameApp::RunFile run;
    for (int index = 0; index < 64; ++index)
    {
      run.universe.push_back(static_cast<std::byte>(index));
    }
    const std::filesystem::path alone = FolderFor(L"SaveAlone");
    const std::filesystem::path beside = FolderFor(L"SaveBeside");
    Assert::IsTrue(run.WriteTo(GameApp::RunFile::PathIn(alone)));
    Assert::IsTrue(GameApp::WriteSettings(beside / GameApp::SETTINGS_FILE_NAME, GameApp::Settings{10, 20, true}));
    Assert::IsTrue(run.WriteTo(GameApp::RunFile::PathIn(beside)));
    Assert::IsTrue(GameApp::WriteSettings(beside / GameApp::SETTINGS_FILE_NAME, GameApp::Settings{90, 0, false}));
    Assert::AreEqual(ReadText(GameApp::RunFile::PathIn(alone)), ReadText(GameApp::RunFile::PathIn(beside)));
  }
};

// D329: the volumes and the mute on the two buses, from the launch and on every change.
TEST_CLASS(SoundscapeSettingsTests)
{
public:
  TEST_METHOD(TheBusesAreSetFromTheSettings)
  {
    GameApp::Soundscape sound;
    Assert::AreEqual(1.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Music), L"The defaults are today's sound");
    Assert::AreEqual(1.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Voice));
    sound.Apply(GameApp::Settings{60, 30, false, 50});
    Assert::AreEqual(0.36f, sound.Engine().BusVolume(NeuronClient::AudioBus::Music), 1e-6f);
    Assert::AreEqual(0.09f, sound.Engine().BusVolume(NeuronClient::AudioBus::Effects), 1e-6f);
    Assert::AreEqual(0.25f, sound.Engine().BusVolume(NeuronClient::AudioBus::Voice), 1e-6f, L"The voice its own (D361)");
    sound.Apply(GameApp::Settings{60, 30, true, 50});
    Assert::AreEqual(0.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Music));
    Assert::AreEqual(0.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Effects));
    Assert::AreEqual(0.0f, sound.Engine().BusVolume(NeuronClient::AudioBus::Voice), L"The mute is all sound");
  }

  TEST_METHOD(AttentionReachesTheEngine)
  {
    GameApp::Soundscape sound;
    sound.SetAttending(false);
    Assert::IsFalse(sound.Engine().Attending());
    sound.SetAttending(true);
    Assert::IsTrue(sound.Engine().Attending());
  }
};

// D332, D439: the Settings page, opened from the gear's menu on the top bar of the Outpost and System map screens.
TEST_CLASS(SettingsPageTests)
{
public:
  TEST_METHOD(ThePageIsLaidOutOnEverySize)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      OpenSettings(bench);
      const GameApp::SystemLayout& layout = bench.screen.Layout();
      Assert::IsTrue(layout.settings.has_value());
      const NeuronClient::Rect page = layout.settings.value_or(NeuronClient::Rect{});
      Assert::IsTrue(page.top >= layout.topBar.bottom && page.bottom <= viewport.height && page.right <= viewport.width);
      const float spacing = bench.Interface().SpacingPixels();
      if (viewport.width < viewport.height)
      {
        Assert::AreEqual(viewport.width - spacing, page.Width(), 0.5f, L"A phone's page covers all under the bar");
      }
      else if (bench.Interface().Class() == NeuronClient::SizeClass::TwoPanes)
      {
        Assert::AreEqual(GameApp::EventRail::ColumnWidth(bench.Interface(), viewport.width), page.Width(), 0.5f,
                         L"A tablet's in the rail's place");
      }
      else
      {
        Assert::AreEqual(1'050.0f, page.Width(), 0.5f, L"A desktop's a sheet's 105 mm");
      }
      Assert::IsTrue(page.right >= viewport.width - spacing, L"At the right");
      for (const NeuronClient::WidgetId control : {GameApp::SETTINGS_MUSIC_SLIDER, GameApp::SETTINGS_EFFECTS_SLIDER,
                                                   GameApp::SETTINGS_VOICE_SLIDER, GameApp::SETTINGS_MUTE, GameApp::SETTINGS_CLOSE})
      {
        const std::optional<NeuronClient::Rect> drawn = bench.Interface().TargetRect(control);
        Assert::IsTrue(drawn.has_value() && page.Contains(drawn->Center()), L"Each control is on the page");
        Assert::IsTrue(drawn.value_or(NeuronClient::Rect{}).Height() >= 89.9f, L"A full 9 mm tall");
      }
      for (const std::wstring_view text : {L"Settings", L"SOUND", L"Music", L"Effects", L"Voice", L"Mute all sound", L"100%"})
      {
        Assert::IsTrue(bench.Shows(text), std::wstring(text).c_str());
      }
      Assert::IsFalse(bench.ShowsStarting(L"Kept on this device"), L"The owner's choice: only its controls");
    }
  }

  TEST_METHOD(TheGearsMenuHoldsSettingsAndQuitGameOnEverySize)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(viewport);
      static_cast<void>(bench.Frame());
      const NeuronClient::Point gear = bench.screen.Bar().Layout().gear.value_or(NeuronClient::Rect{}).Center();
      Assert::IsFalse(bench.TapAt(gear).quit);
      Assert::IsTrue(bench.Shows(L"Settings") && bench.Shows(L"Quit game"));
      const NeuronClient::Rect settings = bench.Interface().TargetRect(GameApp::GAME_MENU_SETTINGS).value_or(NeuronClient::Rect{});
      const NeuronClient::Rect quit = bench.Interface().TargetRect(GameApp::GAME_MENU_QUIT).value_or(NeuronClient::Rect{});
      Assert::IsTrue(settings.Height() >= 89.9f && quit.Height() >= 89.9f, L"A full 9 mm each");
      Assert::IsTrue(settings.bottom < quit.top, L"Settings over Quit game, apart");
      Assert::IsTrue(settings.left >= 0.0f && settings.right <= viewport.width && quit.bottom <= viewport.height);
      Assert::IsTrue(bench.TapAt(quit.Center()).quit, L"Quit game asks the client to close");
      Assert::IsFalse(bench.Frame().quit, L"Once");
      Assert::IsFalse(bench.screen.SettingsOpen());
    }
  }

  TEST_METHOD(EscapeOrATapElsewhereClosesTheMenuAndNothingUnderIt)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    bench.screen.Jump({GameApp::RailJump::Kind::Site, 4, std::nullopt});
    static_cast<void>(bench.Frame());
    const NeuronClient::Point gear = bench.screen.Bar().Layout().gear.value_or(NeuronClient::Rect{}).Center();
    static_cast<void>(bench.TapAt(gear));
    Assert::IsTrue(bench.Interface().AnyPopoverOpen());
    bench.Press(NeuronClient::Key::Escape);
    Assert::IsFalse(bench.Interface().AnyPopoverOpen());
    static_cast<void>(bench.TapAt(gear));
    Assert::IsTrue(bench.Interface().AnyPopoverOpen());
    static_cast<void>(bench.TapAt(gear));
    Assert::IsFalse(bench.Interface().AnyPopoverOpen(), L"The gear again");
    Assert::IsFalse(bench.screen.SettingsOpen());
    Assert::IsTrue(bench.screen.PlanetScreen(bench.cradle)->SheetSite() == 4u, L"The site sheet stays open");
  }

  TEST_METHOD(TheGearOnTheMapOpensItTooAndAgainClosesIt)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Tap(L"System map"));
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Tab() == GameApp::SystemTab::SystemMap);
    OpenSettings(bench);
    static_cast<void>(bench.TapAt(bench.screen.Bar().Layout().gear.value_or(NeuronClient::Rect{}).Center()));
    Assert::IsFalse(bench.screen.SettingsOpen());
  }

  TEST_METHOD(TheGearFitsThePhonesTopBarAtItsFirstRowsEnd)
  {
    SystemBench bench(SYSTEM_PHONE);
    static_cast<void>(bench.Frame());
    const GameApp::TopBarLayout& bar = bench.screen.Bar().Layout();
    Assert::IsTrue(bar.twoRows);
    Assert::IsTrue(bar.gear.has_value());
    const NeuronClient::Rect gear = bar.gear.value_or(NeuronClient::Rect{});
    Assert::IsTrue(gear.left >= bar.mapTab.right, L"After the tabs");
    Assert::IsTrue(gear.top == bar.mapTab.top && gear.bottom == bar.mapTab.bottom, L"On the tabs' row");
    Assert::AreEqual(90.0f, gear.Width(), 0.01f, L"On the bench's phone the tabs leave it its full 9 mm");
    Assert::IsTrue(bar.storeDetail <= GameApp::StoreDetail::Full, L"The stores keep their limits");
  }

  TEST_METHOD(OnThe780PixelPhoneATapAtTheMapTabsEdgeStillOpensTheMap)
  {
    // The preview's phone, 70 mm wide, with text as wide as Inter's: the tabs leave the gear 6.2 mm, and its 9 mm target
    // reaches 1.4 mm over the map tab's. The kit gives a touch where they overlap to the nearer thing drawn.
    NeuronClient::Ui ui(
      [](std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
      {
        const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.605f;
        return NeuronClient::Size{std::min(width, _maxWidth), _style.emPixels * 1.2f};
      });
    const NeuronClient::ScreenMetrics metrics{780.0 / 70.0, true};
    NeuronClient::DrawList draw;
    GameApp::TopBar bar;
    GameApp::TopBar plain;
    const auto frame = [&](GameApp::TopBar& _bar, bool _gear, const std::vector<NeuronClient::InputEvent>& _input)
    {
      draw.Clear();
      ui.Begin({{780.0f, 1'688.0f}, metrics, _input}, draw);
      GameApp::TopBarFacts facts;
      facts.gear = _gear;
      const GameApp::TopBarResult result = _bar.Show(ui, {0.0f, 0.0f, 780.0f, GameApp::TopBar::Height(ui, true)}, facts);
      ui.End();
      return result;
    };
    static_cast<void>(frame(plain, false, {}));
    static_cast<void>(frame(bar, true, {}));
    const GameApp::TopBarLayout& layout = bar.Layout();
    const NeuronClient::Rect gear = layout.gear.value_or(NeuronClient::Rect{});
    const float millimeter = static_cast<float>(metrics.pixelsPerMillimeter);
    Assert::AreEqual(6.2f, gear.Width() / millimeter, 0.15f, L"What the tabs leave");
    const NeuronClient::Rect target = NeuronClient::TargetFor(gear, ui.TargetPixels());
    Assert::IsTrue(target.left < layout.mapTab.right, L"The targets overlap, or this test proves nothing");
    Assert::IsTrue(layout.mapTab == plain.Layout().mapTab, L"The tabs are where they were");
    Assert::IsTrue(layout.storeDetail == plain.Layout().storeDetail, L"The stores keep their detail");

    const NeuronClient::Point edge = {layout.mapTab.right - 0.5f, layout.mapTab.Center().y};
    const GameApp::TopBarResult atEdge = frame(bar, true, {TapEvent(edge)});
    Assert::IsTrue(atEdge.chosen == GameApp::SystemTab::SystemMap, L"The tab's drawn edge is the tab's");
    Assert::IsFalse(ui.AnyPopoverOpen());
    const GameApp::TopBarResult onGear = frame(bar, true, {TapEvent(gear.Center())});
    Assert::IsFalse(onGear.chosen.has_value());
    Assert::IsTrue(ui.AnyPopoverOpen(), L"The gear's menu");
  }

  TEST_METHOD(EscapeClosesThePageAndLeavesTheSiteSheetOpen)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    bench.screen.Jump({GameApp::RailJump::Kind::Site, 4, std::nullopt});
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.PlanetScreen(bench.cradle)->SheetSite() == 4u);
    OpenSettings(bench);
    Assert::IsTrue(bench.screen.PlanetScreen(bench.cradle)->SheetSite() == 4u, L"Opening the page closes nothing");
    bench.Press(NeuronClient::Key::Escape);
    Assert::IsFalse(bench.screen.SettingsOpen());
    Assert::IsTrue(bench.screen.PlanetScreen(bench.cradle)->SheetSite() == 4u, L"One Escape leaves the site sheet open");
    bench.Press(NeuronClient::Key::Escape);
    Assert::IsFalse(bench.screen.PlanetScreen(bench.cradle)->SheetSite().has_value(), L"The next closes it");
  }

  TEST_METHOD(ATapOnASliderIsHeardAtOnceAndKeptOnceItStands)
  {
    SystemBench bench(SYSTEM_PHONE);
    OpenSettings(bench);
    const NeuronClient::Rect slider = bench.Interface().TargetRect(GameApp::SETTINGS_MUSIC_SLIDER).value_or(NeuronClient::Rect{});
    // The knob's half, 2.5 mm, at each end of the track.
    const float left = slider.left + 25.0f;
    const float right = slider.right - 25.0f;
    const GameApp::SystemScreenResult moved = bench.Frame({TapEvent({left + (right - left) * 0.4f, slider.Center().y})});
    Assert::IsTrue(moved.settingsChanged);
    Assert::IsFalse(moved.settingsKeep, L"Not written on the frame it moves");
    Assert::AreEqual(40, bench.screen.CurrentSettings().musicPercent);
    Assert::AreEqual(100, bench.screen.CurrentSettings().effectsPercent);
    const GameApp::SystemScreenResult stood = bench.Frame();
    Assert::IsFalse(stood.settingsChanged);
    Assert::IsTrue(stood.settingsKeep, L"Written once it stands");
    Assert::IsFalse(bench.Frame().settingsKeep, L"And once only");

    const NeuronClient::Rect mute = bench.Interface().TargetRect(GameApp::SETTINGS_MUTE).value_or(NeuronClient::Rect{});
    Assert::IsTrue(bench.Frame({TapEvent(mute.Center())}).settingsChanged);
    Assert::IsTrue(bench.screen.CurrentSettings().muted);
  }

  TEST_METHOD(ClosedOnAChangeNotYetKeptItIsKept)
  {
    SystemBench bench(SYSTEM_DESKTOP);
    OpenSettings(bench);
    const NeuronClient::Rect slider = bench.Interface().TargetRect(GameApp::SETTINGS_EFFECTS_SLIDER).value_or(NeuronClient::Rect{});
    const GameApp::SystemScreenResult moved = bench.Frame({TapEvent({slider.left + 25.0f, slider.Center().y})});
    Assert::IsTrue(moved.settingsChanged && !moved.settingsKeep);
    const GameApp::SystemScreenResult closed = bench.Frame({KeyEvent(NeuronClient::Key::Escape)});
    Assert::IsTrue(closed.settingsKeep, L"Escape on a change not yet written closes the page and keeps it");
    Assert::AreEqual(0, bench.screen.CurrentSettings().effectsPercent);
    Assert::IsFalse(bench.screen.SettingsOpen());
  }

  TEST_METHOD(TheVoiceHasASliderOfItsOwn)
  {
    // D361: below the effects', above the mute, and it moves the voice alone.
    SystemBench bench(SYSTEM_PHONE);
    OpenSettings(bench);
    const NeuronClient::Rect effects = bench.Interface().TargetRect(GameApp::SETTINGS_EFFECTS_SLIDER).value_or(NeuronClient::Rect{});
    const NeuronClient::Rect voice = bench.Interface().TargetRect(GameApp::SETTINGS_VOICE_SLIDER).value_or(NeuronClient::Rect{});
    const NeuronClient::Rect mute = bench.Interface().TargetRect(GameApp::SETTINGS_MUTE).value_or(NeuronClient::Rect{});
    Assert::IsTrue(effects.bottom <= voice.top && voice.bottom <= mute.top);
    Assert::IsTrue(bench.Frame({TapEvent({voice.left + 25.0f, voice.Center().y})}).settingsChanged);
    Assert::AreEqual(0, bench.screen.CurrentSettings().voicePercent);
    Assert::AreEqual(100, bench.screen.CurrentSettings().effectsPercent);
    Assert::AreEqual(100, bench.screen.CurrentSettings().musicPercent);
  }

  TEST_METHOD(TheKeysStepAVolumeByFivePercent)
  {
    SystemBench bench(SYSTEM_DESKTOP);
    bench.interaction = NeuronClient::InteractionMode::Mouse;
    OpenSettings(bench);
    // Tab moves the focus through the screen's controls, in the order they were drawn, until it reaches the slider.
    for (int step = 0; step < 400 && bench.Interface().KeyboardFocus() != GameApp::SETTINGS_MUSIC_SLIDER; ++step)
    {
      bench.Press(NeuronClient::Key::Tab);
    }
    Assert::IsTrue(bench.Interface().KeyboardFocus() == GameApp::SETTINGS_MUSIC_SLIDER);
    bench.Press(NeuronClient::Key::Left);
    Assert::AreEqual(95, bench.screen.CurrentSettings().musicPercent);
    Assert::IsTrue(bench.Interface().KeyboardFocus() == GameApp::SETTINGS_MUSIC_SLIDER, L"Left keeps the focus");
  }
};

// D329: each cue fires from its own event and from nothing else, and never while the player is away.
TEST_CLASS(CueTests)
{
public:
  TEST_METHOD(EachInterfaceCueIsFiredByItsEventAndByNothingElse)
  {
    GameApp::CueDirector cues;
    static_cast<void>(cues.Frame({}));
    Assert::IsTrue(cues.Frame({}) == CuePlay{}, L"Nothing happened, nothing plays");
    Assert::IsTrue(cues.Frame({1, 0, true, false, {}, true}).control == ControlCue::Press);
    Assert::IsTrue(cues.Frame({0, 1, true, false, {}, true}).control == ControlCue::Press, L"A sheet a tap on no control opened");
    Assert::IsFalse(cues.Frame({0, 1, false, false, {}, true}).control.has_value(), L"A sheet drawn after its press adds nothing");
    Assert::IsFalse(cues.Frame({0, 0, true, false, {}, true}).control.has_value(), L"A tap or a key that does nothing");
    Assert::IsTrue(cues.Frame({1, 1, true, true, {}, true}).control == ControlCue::OrderConfirmed, L"The order, before all");
    Assert::IsTrue(cues.Frame({0, 0, false, true, {}, true}).control == ControlCue::OrderConfirmed);
    for (const CueFrame& frame : {CueFrame{1, 0, true, false}, CueFrame{0, 1, true, false}, CueFrame{0, 0, false, true}})
    {
      Assert::IsFalse(cues.Frame(frame).alert.has_value(), L"No control plays a report");
    }
  }

  // D438: one click for a window opened, whatever opened it, and none more as it appears or closes.
  TEST_METHOD(AWindowOpenedClicksOnceAndEscapeClosesItInSilence)
  {
    using NeuronClient::Key;
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      SystemBench bench(size);
      static_cast<void>(bench.Frame());
      const NeuronClient::Point gear = bench.screen.Bar().Layout().gear.value_or(NeuronClient::Rect{}).Center();
      Assert::AreEqual(1, Clicks(bench, TapEvent(gear)), L"The gear");
      Assert::AreEqual(1, Clicks(bench, TapEvent(CenterOf(bench, GameApp::GAME_MENU_SETTINGS))), L"Settings, in its menu");
      Assert::IsTrue(bench.screen.SettingsOpen());
      Assert::AreEqual(0, Clicks(bench, KeyEvent(Key::Escape)), L"Escape");
      Assert::IsFalse(bench.screen.SettingsOpen());
      Assert::AreEqual(1, Clicks(bench, TapEvent(gear)));
      Assert::AreEqual(1, Clicks(bench, TapEvent(CenterOf(bench, GameApp::GAME_MENU_SETTINGS))));
      const NeuronClient::Rect cross = bench.Interface().TargetRect(GameApp::SETTINGS_CLOSE).value_or(NeuronClient::Rect{});
      Assert::AreEqual(1, Clicks(bench, TapEvent(cross.Center())), L"The cross is a control");
      Assert::IsFalse(bench.screen.SettingsOpen());

      bench.OnTheMap();
      bench.Press(Key::Escape);
      Assert::IsFalse(bench.screen.Layout().card.has_value());
      const NeuronClient::Rect map = bench.screen.Layout().map;
      const auto& discs = bench.screen.Map().Scene().discs;
      const auto home = std::ranges::find(discs, std::optional{bench.cradle}, &GameApp::SceneDisc::body);
      Assert::IsTrue(home != discs.end());
      const NeuronClient::Point at = {home->pixel.x + map.left, home->pixel.y + map.top};
      Assert::AreEqual(1, Clicks(bench, TapEvent(at)), L"A body of the map, which is no control");
      Assert::IsTrue(bench.screen.Layout().card.has_value());
      Assert::AreEqual(0, Clicks(bench, KeyEvent(Key::Escape)));
      Assert::IsFalse(bench.screen.Layout().card.has_value());
      Assert::AreEqual(1, Clicks(bench, KeyEvent(Key::PageDown)), L"A key");
      Assert::IsTrue(bench.screen.Layout().card.has_value());
    }
  }

  TEST_METHOD(TheFirstFrameLearnsWhatIsShownAndANewCardPlaysOnce)
  {
    GameApp::CueDirector cues;
    const std::vector<CueCard> launch = {{1, false}, {2, true}};
    Assert::IsTrue(cues.Frame({0, 0, false, false, launch, true}) == CuePlay{}, L"A launch, a restore and its catch-up play nothing");
    Assert::IsTrue(cues.Frame({0, 0, false, false, launch, true}) == CuePlay{});
    const std::vector<CueCard> news = {{1, false}, {2, true}, {3, false}};
    Assert::IsTrue(cues.Frame({0, 0, false, false, news, true}).alert == AlertCue::Report);
    Assert::IsFalse(cues.Frame({0, 0, false, false, news, true}).alert.has_value(), L"Once");
    const std::vector<CueCard> raid = {{3, false}, {4, false}, {5, true}};
    const CuePlay both = cues.Frame({1, 0, true, false, raid, true});
    Assert::IsTrue(both.alert == AlertCue::Threat, L"A threat over a report in the same frame");
    Assert::IsTrue(both.control == ControlCue::Press, L"A press and an arrival each play");
    Assert::IsFalse(cues.Frame({0, 0, false, false, {}, true}).alert.has_value(), L"A card gone plays nothing");
  }

  TEST_METHOD(WhileAwayNothingPlaysAndOnReturnOneCueStandsForAllThatArrived)
  {
    GameApp::CueDirector cues;
    std::vector<CueCard> shown = {{1, false}};
    static_cast<void>(cues.Frame({0, 0, false, false, shown, true}));
    // Behind another window the screen still draws, and what arrives is heard of, not played.
    for (const CueCard card : {CueCard{2, false}, CueCard{3, true}, CueCard{4, false}})
    {
      shown.push_back(card);
      Assert::IsTrue(cues.Frame({1, 1, true, true, shown, false}) == CuePlay{}, L"Nothing plays while away");
    }
    const CuePlay back = cues.Frame({0, 0, false, false, shown, true});
    Assert::IsTrue(back.alert == AlertCue::Threat, L"One cue for all of it: a threat, since one of them was");
    Assert::IsFalse(cues.Frame({0, 0, false, false, shown, true}).alert.has_value(), L"And no more");

    const std::vector<CueCard> next = {{5, false}};
    static_cast<void>(cues.Frame({0, 0, false, false, next, false}));
    Assert::IsTrue(cues.Frame({0, 0, false, false, next, true}).alert == AlertCue::Report, L"A report, where none was a threat");
  }

  TEST_METHOD(AfterASleepTheFirstFrameBackPlaysOneCue)
  {
    // Asleep or minimised, no frame is drawn: everything that arrived is new on the first frame back, and plays as one.
    GameApp::CueDirector cues;
    const std::vector<CueCard> slept = {{1, false}};
    static_cast<void>(cues.Frame({0, 0, false, false, slept, true}));
    const std::vector<CueCard> woke = {{1, false}, {2, false}, {3, false}, {4, true}, {5, false}};
    const CuePlay back = cues.Frame({0, 0, false, false, woke, true});
    Assert::IsTrue(back.alert == AlertCue::Threat);
    Assert::IsFalse(back.control.has_value());
  }

  TEST_METHOD(ANewRunLearnsAgain)
  {
    GameApp::CueDirector cues;
    const std::vector<CueCard> old = {{1, false}};
    static_cast<void>(cues.Frame({0, 0, false, false, old, true}));
    cues.Forget();
    const std::vector<CueCard> fresh = {{7, false}, {8, true}};
    Assert::IsTrue(cues.Frame({0, 0, false, false, fresh, true}) == CuePlay{});
  }

  TEST_METHOD(TheCardsACueHearsAndTheirKeys)
  {
    using GameApp::RailItem;
    using GameApp::RailSection;
    const auto item = [](RailSection _section, std::wstring _title, bool _threat = false)
    {
      RailItem made;
      made.section = _section;
      made.title = std::move(_title);
      made.threat = _threat;
      return made;
    };
    std::vector<RailItem> items = {item(RailSection::News, L"Mine 2 done"),
                                   item(RailSection::Decision, L"A request"),
                                   item(RailSection::Offer, L"A trader"),
                                   item(RailSection::InFlight, L"Survey ship"),
                                   item(RailSection::ComingUp, L"Lab ends"),
                                   item(RailSection::Hint, L"Your first build"),
                                   item(RailSection::ComingUp, L"Cradle under siege", true)};
    std::vector<CueCard> cards;
    GameApp::AddCueCards(cards, items);
    Assert::AreEqual(std::size_t{4}, cards.size(), L"News, a decision, an offer and a siege; not what is in flight, coming or a hint");
    Assert::IsFalse(cards[0].threat || cards[1].threat || cards[2].threat);
    Assert::IsTrue(cards[3].threat);

    // A card's key is what it concerns, not the words the clock changes.
    RailItem news = items[0];
    news.detail = L"Ended 3 min ago";
    std::vector<CueCard> again;
    GameApp::AddCueCards(again, std::vector<RailItem>{news});
    Assert::IsTrue(again.front().key == cards[0].key);
    news.at = CommonLogic::SimTime{} + CommonLogic::SimDuration::Hours(2);
    again.clear();
    GameApp::AddCueCards(again, std::vector<RailItem>{news});
    Assert::IsFalse(again.front().key == cards[0].key, L"The same words at another time are another card");
    RailItem answer = item(RailSection::Decision, L"Unknown ships heading for Cradle", true);
    answer.jump = {GameApp::RailJump::Kind::Answer, 2};
    RailItem later = answer;
    later.title = L"Unknown ships closing on Cradle";
    std::vector<CueCard> situations;
    GameApp::AddCueCards(situations, std::vector<RailItem>{answer, later});
    Assert::IsTrue(situations[0].key == situations[1].key, L"A situation is itself however its words read");
  }

  TEST_METHOD(AStoreLosingItsOutputIsAThreatAndAFullStoreStandingStillIsNot)
  {
    GameApp::PoolReading pool;
    pool.materials = {1'500, 1'500, 0, 60};
    pool.propellant = {600, 600, 0, 0};
    std::vector<CueCard> cards;
    GameApp::AddStoreCueCards(cards, 0, pool);
    Assert::AreEqual(std::size_t{1}, cards.size());
    Assert::IsTrue(cards.front().threat);
    std::vector<CueCard> veil;
    GameApp::AddStoreCueCards(veil, 1, pool);
    Assert::IsFalse(veil.front().key == cards.front().key, L"Each outpost's store is its own");
  }

  TEST_METHOD(TheOutpostsViewIsHeardOnItsTabAndNothingOfItOnTheMap)
  {
    // C-40 (D329): the world events are the base view's; the map, a chart at the scale of AU, places no sound.
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.BaseHearingNow().has_value(), L"The outpost's screen on show is heard");
    static_cast<void>(bench.Tap(L"System map"));
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.screen.BaseHearingNow().has_value(), L"Nothing on the map");
  }

  TEST_METHOD(ARaidToAnswerReachesTheCuesAsAThreat)
  {
    constexpr CommonLogic::ForceId SCOUT{9};
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    const std::vector<CueCard> before = bench.screen.CueCards();
    Assert::IsFalse(std::ranges::any_of(before, &CueCard::threat));
    bench.HearScout(SCOUT);
    static_cast<void>(bench.Frame());
    const std::vector<CueCard>& after = bench.screen.CueCards();
    Assert::IsTrue(std::ranges::any_of(after, &CueCard::threat), L"The scout's situation is a threat card");
    // Whichever tab is shown, the same cards: a tab changed is no arrival.
    static_cast<void>(bench.Tap(L"System map"));
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.CueCards() == after);
  }
};

} // namespace GameAppTests
