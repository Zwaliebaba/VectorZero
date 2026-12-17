#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace NeuronClient
{

/// The wall time of a launch, from the process's creation to its first frame on screen (ADR-081): the end of each step as
/// milliseconds since Windows created the process, and the parts a step is made of, each as the milliseconds it took. It
/// is a measurement, for the owner and the application smoke test; nothing the game decides reads it. One thread writes
/// it.
class StartupTimeline
{
public:
  /// Milliseconds from this process's creation, as Windows recorded it, to now; 0 where Windows cannot say.
  [[nodiscard]] static double SinceProcessStart() noexcept;

  /// The step _name ended now.
  void Mark(std::wstring_view _name);
  /// The step _name ended at _atMilliseconds since the process was created.
  void MarkAt(std::wstring_view _name, double _atMilliseconds);
  /// A part of the step marked last, _name, took _milliseconds.
  void AddPart(std::wstring_view _name, double _milliseconds);
  /// A figure of the step marked last, _name, that is _value of _unit: what the step covered, rather than its time.
  void AddFigure(std::wstring_view _name, double _value, std::wstring_view _unit);

  /// The timeline as lines for the debugger, each beginning "Vector:Zero startup:" and ending in a newline: a step as the
  /// time it ended and the time since the step before it, a part indented beneath its step with the time it took.
  [[nodiscard]] std::vector<std::wstring> Lines() const;
  /// Each of Lines to the debugger.
  void Report() const;

private:
  struct Entry
  {
    std::wstring name;
    double milliseconds = 0.0; // or the figure's value
    bool part = false;
    std::wstring unit = L"ms"; // a part's
  };
  std::vector<Entry> m_entries;
};

} // namespace NeuronClient
