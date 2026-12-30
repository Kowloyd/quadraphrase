#pragma once
#include "StepGrid.h"
namespace qp::ui {
class Page : public juce::Component { public: Page(QuadraphaseProcessor& p, View& v) : proc(p), view(v) {} virtual void tick() {} virtual void stateChanged() {} std::function<void(int)> openEditor; std::function<void()> rebuild;
protected: template <class T, class... A> T* add(A&&... a) { auto* c = new T(std::forward<A>(a)...); owned.add(c); addAndMakeVisible(c); return c; }
    void text(juce::Graphics& g, const juce::String& s, int x, int y, int w, bool strong = false) { g.setColour(strong ? col::text : col::dim); g.setFont(font(strong ? 14.f : 12.f, strong)); g.drawText(s, x, y, w, 18, juce::Justification::centredLeft); }
    QuadraphaseProcessor& proc; View& view; juce::OwnedArray<juce::Component> owned; };
inline constexpr int kW = 1200, kH = 676;      // logical page size
std::unique_ptr<Page> makePage(int tab, int sub, QuadraphaseProcessor&, View&);
juce::StringArray tabNames();
juce::StringArray editorTabs();
}
