#pragma once
#include <string>
#include <vector>

namespace Zorb::Core
{
    // logical section of the debug overlay
    struct DebugOverlaySection
    {
        std::string              title;
        std::vector<std::string> lines;

        void AddLine(const std::string& text)
        {
            lines.push_back(text);
        }
    };

    //  visibility flag
    //  list of sections with text
    class DebugOverlayState
    {
    public:
        DebugOverlayState() = default;

        [[nodiscard]] bool IsVisible() const noexcept { return m_visible; }
        void SetVisible(bool visible) noexcept { m_visible = visible; }

        // removes all sections
        void Clear() noexcept
        {
            m_sections.clear();
        }

        // adds a section with title and returns a link to it
        DebugOverlaySection& AddSection(const std::string& title)
        {
            m_sections.push_back(DebugOverlaySection{ title, {} });
            return m_sections.back();
        }

        [[nodiscard]] const std::vector<DebugOverlaySection>& GetSections() const noexcept
        {
            return m_sections;
        }

    private:
        bool m_visible = false;
        std::vector<DebugOverlaySection> m_sections;
    };

    // data provider interface for debug overlay
    class IDebugOverlayProvider
    {
    public:
        virtual ~IDebugOverlayProvider() = default;

        //  adds its sections/rows to the passed state
        virtual void BuildDebugOverlay(DebugOverlayState& state) = 0;
    };
}