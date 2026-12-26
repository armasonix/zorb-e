#include "pch.h"
#include "ExtractionDemoEntry.h"
#include "DemoRaidLogging.h"
#include "PreRaidDiceGate.h"
#include "RaidSession.h"
#include "Gameplay/Components.h"
#include "Gameplay/DebugOverlayGameplay.h"
#include "Gameplay/PerkTree.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/Missions.h"
#include "Gameplay/RaidDiceModifiers.h"
#include "Gameplay/RpgState.h"
#include "Gameplay/HubTradersRoster.h"
#include "Gameplay/HubUi.h"
#include "Gameplay/HubCommerce.h"
#include "Platform/Window.h"
#include "core/RunMetadata.h"
#include "core/WorldTime.h"
#include "core/DebugOverlay.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"
#include "Input/SDL2InputSource.h"
#include "Input/EdgeInputSource.h"
#include "Input/Input.h"
#include "Render/SDL2RenderBackend.h"
#include "Render/DebugOverlayRenderer.h"
#include "Audio/AudioBackend.h"
#include "Audio/SDLAudioBackend.h"
#include "Gameplay/MetaSaveLoadFile.h"
#include "core/Logger.h"
#include <SDL.h>
#include <stdint.h>
#include <string>

using namespace Zorb;
using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;
using namespace Zorb::Render;
using namespace Zorb::Input;
using namespace Zorb::Audio;
using Zorb::Core::RunMetadata;
using Zorb::Core::WorldTime;
using Zorb::Core::DebugOverlayState;

static Zorb::Core::DebugOverlayState* g_debugOverlayState = nullptr;
static Zorb::Render::DebugOverlayRenderer* g_debugOverlayRenderer = nullptr;

class DemoWindowAdapter : public Zorb::Platform::IWindow
{
public:
    DemoWindowAdapter(SDL_Window* window, int w, int h)
        : m_window(window), m_size{ w, h }
    {
    }

    void PumpEvents() override {}
    bool ShouldClose() const override { return false; }
    Zorb::Platform::WindowSize GetSize() const override { return m_size; }

    void SetTitle(const std::string& title) override
    {
        if (m_window)
            SDL_SetWindowTitle(m_window, title.c_str());
    }

private:
    SDL_Window* m_window = nullptr;
    Zorb::Platform::WindowSize  m_size;
};

float ComputeDeltaSeconds(std::uint64_t& lastTicks)
{
    std::uint64_t now = SDL_GetTicks64();
    float dt = (now - lastTicks) / 1000.0f;
    lastTicks = now;
    if (dt > 0.1f) dt = 0.1f; // stall after alt-tab
    return dt;
}

static bool RunHubMenuScreen(
    DemoWindowAdapter& window,
    SDL2RenderBackend& renderBackend,
    bool& quitApplication,
    ExtractionMetaState& meta,
    RaidLoadout& loadout,
    std::vector<MissionDescriptor>& missions,
    int& selectedMissionIndex,
    RunMetadata& runMetadata,
    RpgAttributes& rpgAttrs,
    RpgProgression& rpgProg,
    OwnedPerks& rpgPerks)
{
    if (missions.empty())
    {
        BuildDefaultMissionList(missions);
    }

    if (missions.empty())
    {
        return true;
    }

    auto LogStashSummary = [](const ExtractionMetaState& metaState)
        {
            const auto itemCount = metaState.stash.items.size();
            Zorb::Core::LogInfo("[HUB] Stash: " + std::to_string(itemCount) + " items");
        };

    auto ShowStashScreen = [&](ExtractionMetaState& metaState, RaidLoadout& raidLoadout)
        {
            int cursorX = 0;
            int cursorY = 0;
            bool inScreen = true;

            auto kindColor = [](ItemKind kind) -> Color
                {
                    switch (kind)
                    {
                    case ItemKind::HealthPotion: return Color{ 0.1f, 0.85f, 0.85f, 1.0f };
                    case ItemKind::FoodRation: return Color{ 0.95f, 0.55f, 0.15f, 1.0f };
                    case ItemKind::WaterBottle: return Color{ 0.25f, 0.45f, 0.95f, 1.0f };
                    case ItemKind::Bandage: return Color{ 0.9f, 0.9f, 0.9f, 1.0f };
                    case ItemKind::Sword:
                    case ItemKind::Axe:
                    case ItemKind::AK47:
                    case ItemKind::Colt1911:
                        return Color{ 0.95f, 0.85f, 0.2f, 1.0f };
                    case ItemKind::Backpack_3x3:
                    case ItemKind::Backpack_5x5:
                    case ItemKind::Backpack_7x7:
                        return Color{ 0.62f, 0.2f, 0.95f, 1.0f };
                    default:
                        return Color{ 0.55f, 0.55f, 0.55f, 1.0f };
                    }
                };

            auto itemAt = [](const JigsawGrid& grid, const std::vector<JigsawItemInstance>& items, int x, int y) -> int
                {
                    if (!grid.IsValid() || x < 0 || y < 0 || x >= grid.width || y >= grid.height)
                        return -1;
                    const auto& slot = grid.slots[static_cast<std::size_t>(y * grid.width + x)];
                    if (!slot.occupied || slot.itemIndex < 0
                        || slot.itemIndex >= static_cast<int>(items.size()))
                        return -1;
                    return slot.itemIndex;
                };

            auto drawGrid = [&](const JigsawGrid& grid,
                const std::vector<JigsawItemInstance>& items,
                float originX,
                float originY,
                bool showCursor)
                {
                    if (!grid.IsValid())
                        return;
                    constexpr float kCell = 28.0f;
                    for (int y = 0; y < grid.height; ++y)
                    {
                        for (int x = 0; x < grid.width; ++x)
                        {
                            RectF cell;
                            cell.x = originX + static_cast<float>(x) * kCell;
                            cell.y = originY + static_cast<float>(y) * kCell;
                            cell.width = kCell - 2.0f;
                            cell.height = kCell - 2.0f;
                            const int index = itemAt(grid, items, x, y);
                            Color fill{ 0.12f, 0.12f, 0.14f, 1.0f };
                            if (index >= 0)
                                fill = kindColor(items[static_cast<std::size_t>(index)].kind);
                            renderBackend.DrawFilledRect(cell, fill);
                            if (showCursor && x == cursorX && y == cursorY)
                            {
                                RectF mark = cell;
                                mark.x += 2.0f;
                                mark.y += 2.0f;
                                mark.width -= 4.0f;
                                mark.height -= 4.0f;
                                renderBackend.DrawFilledRect(mark, Color{ 1.0f, 1.0f, 1.0f, 0.35f });
                            }
                        }
                    }
                };

            while (inScreen && !quitApplication)
            {
                const int gridW = metaState.stash.grid.IsValid() ? metaState.stash.grid.width : 1;
                const int gridH = metaState.stash.grid.IsValid() ? metaState.stash.grid.height : 1;
                if (cursorX >= gridW) cursorX = gridW - 1;
                if (cursorY >= gridH) cursorY = gridH - 1;
                if (cursorX < 0) cursorX = 0;
                if (cursorY < 0) cursorY = 0;

                SDL_Event e;
                while (SDL_PollEvent(&e))
                {
                    if (e.type == SDL_QUIT)
                    {
                        quitApplication = true;
                        return;
                    }
                    if (e.type == SDL_KEYDOWN)
                    {
                        if (e.key.keysym.sym == SDLK_ESCAPE)
                            inScreen = false;
                        else if (e.key.keysym.sym == SDLK_LEFT || e.key.keysym.sym == SDLK_a)
                            cursorX = (cursorX + gridW - 1) % gridW;
                        else if (e.key.keysym.sym == SDLK_RIGHT || e.key.keysym.sym == SDLK_d)
                            cursorX = (cursorX + 1) % gridW;
                        else if (e.key.keysym.sym == SDLK_UP || e.key.keysym.sym == SDLK_w)
                            cursorY = (cursorY + gridH - 1) % gridH;
                        else if (e.key.keysym.sym == SDLK_DOWN || e.key.keysym.sym == SDLK_s)
                            cursorY = (cursorY + 1) % gridH;
                        else if (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_SPACE)
                        {
                            const int index = itemAt(metaState.stash.grid, metaState.stash.items, cursorX, cursorY);
                            if (index >= 0)
                                TryMoveStashItemToLoadout(metaState, raidLoadout, index);
                        }
                    }
                }

                renderBackend.BeginFrame();
                renderBackend.Clear(Color::Black());
                renderBackend.DrawText("Stash", 48.0f, 24.0f, Color::White());
                renderBackend.DrawText("Arrows move    Enter take    Esc back", 48.0f, 48.0f, Color::White());
                drawGrid(metaState.stash.grid, metaState.stash.items, 48.0f, 80.0f, true);

                renderBackend.DrawText("Backpack", 420.0f, 24.0f, Color::White());
                drawGrid(raidLoadout.backpack.grid, raidLoadout.backpack.items, 420.0f, 80.0f, false);
                renderBackend.DrawText("Pockets", 420.0f, 250.0f, Color::White());
                drawGrid(raidLoadout.pockets.grid, raidLoadout.pockets.items, 420.0f, 280.0f, false);

                const int underCursor = itemAt(metaState.stash.grid, metaState.stash.items, cursorX, cursorY);
                const char* label = (underCursor >= 0)
                    ? ItemKindLabel(metaState.stash.items[static_cast<std::size_t>(underCursor)].kind)
                    : "Empty";
                renderBackend.DrawText(label, 48.0f, 80.0f + 28.0f * static_cast<float>(gridH) + 12.0f, Color::White());

                renderBackend.EndFrame();
                SDL_Delay(16);
            }
        };

    auto LogLoadoutSummary = [](const RaidLoadout& l)
        {
            auto logContainer = [](const char* label, const ContainerInstance& c)
                {
                    const bool hasGrid = c.grid.IsValid();
                    Zorb::Core::LogInfo(
                        std::string("  ") + label + ": "
                        + (hasGrid ? "equipped" : "none")
                        + ", grid=" + std::to_string(c.grid.width) + "x" + std::to_string(c.grid.height)
                        + ", items=" + std::to_string(c.items.size()));
                };

            Zorb::Core::LogInfo("[HUB] Loadout summary:");
            Zorb::Core::LogInfo("  Slots total: " + std::to_string(l.slots.size()));
            logContainer("Pockets", l.pockets);
            logContainer("ChestRig", l.chestRig);
            logContainer("Backpack", l.backpack);

            if (!l.backpack.grid.IsValid() && !l.pockets.grid.IsValid() && !l.chestRig.grid.IsValid())
            {
                Zorb::Core::ReportCritical(
                    "raid loadout has no valid containers; continuing with empty carry capacity");
            }
        };

    auto ShowLoadoutScreen = [&](const RaidLoadout& l)
        {
            struct SlotView
            {
                EquipmentSlotType type;
                const char* name;
            };
            const SlotView slots[] = {
                { EquipmentSlotType::Head, "Head" },
                { EquipmentSlotType::Chest, "Chest" },
                { EquipmentSlotType::ChestRig, "Chest rig" },
                { EquipmentSlotType::Hands, "Hands" },
                { EquipmentSlotType::Legs, "Legs" },
                { EquipmentSlotType::Feet, "Feet" },
                { EquipmentSlotType::PrimaryWeapon, "Primary" },
                { EquipmentSlotType::SecondaryWeapon, "Pistol" },
                { EquipmentSlotType::MeleeWeapon, "Melee" },
                { EquipmentSlotType::Backpack, "Backpack" },
                { EquipmentSlotType::Pockets, "Pockets" }
            };
            constexpr int kSlotCount = 11;
            int cursor = 0;
            bool inScreen = true;
            while (inScreen && !quitApplication)
            {
                SDL_Event e;
                while (SDL_PollEvent(&e))
                {
                    if (e.type == SDL_QUIT)
                    {
                        quitApplication = true;
                        return;
                    }
                    if (e.type == SDL_KEYDOWN)
                    {
                        if (e.key.keysym.sym == SDLK_ESCAPE)
                            inScreen = false;
                        else if (e.key.keysym.sym == SDLK_LEFT || e.key.keysym.sym == SDLK_a
                            || e.key.keysym.sym == SDLK_UP || e.key.keysym.sym == SDLK_w)
                            cursor = (cursor + kSlotCount - 1) % kSlotCount;
                        else if (e.key.keysym.sym == SDLK_RIGHT || e.key.keysym.sym == SDLK_d
                            || e.key.keysym.sym == SDLK_DOWN || e.key.keysym.sym == SDLK_s)
                            cursor = (cursor + 1) % kSlotCount;
                    }
                }

                renderBackend.BeginFrame();
                renderBackend.Clear(Color::Black());
                renderBackend.DrawText("Loadout    arrows move    Esc back", 48.0f, 36.0f, Color::White());

                for (int i = 0; i < kSlotCount; ++i)
                {
                    const float x = 48.0f + static_cast<float>(i % 6) * 96.0f;
                    const float y = 100.0f + static_cast<float>(i / 6) * 120.0f;
                ItemKind kind{};
                bool occupied = GetEquippedItemKind(l, slots[i].type, kind);
                if (!occupied && slots[i].type == EquipmentSlotType::Pockets && l.pockets.grid.IsValid())
                {
                    occupied = true;
                    kind = ItemKind::Pockets_Default;
                }
                    Color fill{ 0.16f, 0.16f, 0.18f, 1.0f };
                    if (occupied)
                    {
                        if (kind == ItemKind::AK47 || kind == ItemKind::Colt1911 || kind == ItemKind::Sword)
                            fill = Color{ 0.95f, 0.85f, 0.2f, 1.0f };
                        else if (IsBackpackItem(kind))
                            fill = Color{ 0.62f, 0.2f, 0.95f, 1.0f };
                        else
                            fill = Color{ 0.35f, 0.55f, 0.75f, 1.0f };
                    }
                    RectF cell{ x, y, 72.0f, 72.0f };
                    renderBackend.DrawFilledRect(cell, fill);
                    if (i == cursor)
                    {
                        RectF mark{ x + 4.0f, y + 4.0f, 64.0f, 64.0f };
                        renderBackend.DrawFilledRect(mark, Color{ 1.0f, 1.0f, 1.0f, 0.28f });
                    }
                    renderBackend.DrawText(slots[i].name, x, y + 76.0f, Color::White());
                }

                ItemKind hovered{};
                const char* detail = "empty";
                if (slots[cursor].type == EquipmentSlotType::Pockets && l.pockets.grid.IsValid()
                    && !GetEquippedItemKind(l, slots[cursor].type, hovered))
                    detail = "Pockets";
                else if (GetEquippedItemKind(l, slots[cursor].type, hovered))
                    detail = ItemKindLabel(hovered);
                std::string caption = slots[cursor].name;
                caption += ": ";
                caption += detail;
                renderBackend.DrawText(caption, 48.0f, 400.0f, Color::White());

                renderBackend.EndFrame();
                SDL_Delay(16);
            }
        };

    auto ShowTextModal = [&](const std::string& line1, const std::string& line2)
        {
            bool inScreen = true;
            while (inScreen && !quitApplication)
            {
                SDL_Event e;
                while (SDL_PollEvent(&e))
                {
                    if (e.type == SDL_QUIT)
                    {
                        quitApplication = true;
                        return;
                    }
                    if (e.type == SDL_KEYDOWN)
                    {
                        inScreen = false;
                    }
                }

                renderBackend.BeginFrame();
                renderBackend.Clear(Color::Black());

                auto size = window.GetSize();
                const float screenW = static_cast<float>(size.width);
                const float screenH = static_cast<float>(size.height);

                const float x = screenW * 0.5f - 260.0f;
                float       y = screenH * 0.5f - 20.0f;
                const float step = 24.0f;
                Color color = Color::White();

                renderBackend.DrawText(line1, x, y + 0 * step, color);
                renderBackend.DrawText(line2, x, y + 1 * step, color);
                renderBackend.DrawText("Press any key to return", x, y + 3 * step, color);

                renderBackend.EndFrame();

                SDL_Delay(16);
            }
        };

    auto RunTradersFlow = [&](const std::vector<NpcIdentity>& roster)
        {
            HubUiState ui{};
            ui.screen = HubScreenKind::TradersList;
            ui.tradersListIndex = 0;
            ui.traderEntryIndex = 0;
            ui.selectedTrader.reset();

            auto FindTraderById = [&](NpcId id) -> const NpcIdentity*
                {
                    for (const auto& trader : roster)
                    {
                        if (trader.id == id)
                        {
                            return &trader;
                        }
                    }
                    return nullptr;
                };

            bool inFlow = true;

            while (inFlow && !quitApplication)
            {
                InputState input{};

                SDL_Event e;
                while (SDL_PollEvent(&e))
                {
                    if (e.type == SDL_QUIT)
                    {
                        quitApplication = true;
                        return;
                    }
                    if (e.type == SDL_KEYDOWN)
                    {
                        switch (e.key.keysym.sym)
                        {
                        case SDLK_UP:
                        case SDLK_w:
                            input.moveUp = true;
                            break;

                        case SDLK_DOWN:
                        case SDLK_s:
                            input.moveDown = true;
                            break;

                        case SDLK_RETURN:
                        case SDLK_SPACE:
                            input.confirmPressed = true;
                            break;

                        case SDLK_ESCAPE:
                            input.cancelPressed = true;
                            break;

                        default:
                            break;
                        }
                    }
                }

                const HubUiAction action = StepHubUiState(ui, input, roster);

                if (action == HubUiAction::ShowTradeStub)
                {
                    std::vector<TradeOffer> offers;
                    if (ui.selectedTrader)
                        FillTraderOffers(*ui.selectedTrader, offers);
                    int offerIndex = 0;
                    int tradeSide = 1;
                    int packCursorX = 0;
                    int packCursorY = 0;
                    bool shopping = true;
                    while (shopping && !quitApplication)
                    {
                        ContainerInstance* panels[3] = {
                            loadout.backpack.grid.IsValid() ? &loadout.backpack : nullptr,
                            loadout.pockets.grid.IsValid() ? &loadout.pockets : nullptr,
                            loadout.chestRig.grid.IsValid() ? &loadout.chestRig : nullptr
                        };
                        int panelCount = 0;
                        int panelMap[3] = {};
                        for (int i = 0; i < 3; ++i)
                        {
                            if (panels[i])
                                panelMap[panelCount++] = i;
                        }
                        if (panelCount == 0)
                            tradeSide = 1;

                        SDL_Event ev;
                        while (SDL_PollEvent(&ev))
                        {
                            if (ev.type == SDL_QUIT)
                            {
                                quitApplication = true;
                                shopping = false;
                            }
                            else if (ev.type == SDL_KEYDOWN)
                            {
                                if (ev.key.keysym.sym == SDLK_ESCAPE)
                                    shopping = false;
                                else if (ev.key.keysym.sym == SDLK_TAB && panelCount > 0)
                                    tradeSide = tradeSide == 0 ? 1 : 0;
                                else if (tradeSide == 1 && !offers.empty())
                                {
                                    if (ev.key.keysym.sym == SDLK_LEFT || ev.key.keysym.sym == SDLK_a)
                                        offerIndex = (offerIndex + static_cast<int>(offers.size()) - 1) % static_cast<int>(offers.size());
                                    else if (ev.key.keysym.sym == SDLK_RIGHT || ev.key.keysym.sym == SDLK_d)
                                        offerIndex = (offerIndex + 1) % static_cast<int>(offers.size());
                                    else if (ev.key.keysym.sym == SDLK_RETURN || ev.key.keysym.sym == SDLK_SPACE)
                                    {
                                        const TradeOffer& offer = offers[static_cast<std::size_t>(offerIndex)];
                                        if (TryBuyOfferIntoLoadout(meta, loadout, offer))
                                        {
                                            Zorb::Core::LogInfo(
                                                std::string("[HUB] Bought ")
                                                + (offer.label ? offer.label : ItemKindLabel(offer.kind))
                                                + " for " + std::to_string(offer.price)
                                                + " credits");
                                        }
                                        else
                                        {
                                            Zorb::Core::LogWarn(
                                                std::string("[HUB] Buy failed for ")
                                                + (offer.label ? offer.label : ItemKindLabel(offer.kind))
                                                + " (price=" + std::to_string(offer.price)
                                                + ", credits=" + std::to_string(meta.credits) + ")");
                                        }
                                    }
                                }
                                else if (tradeSide == 0 && panelCount > 0)
                                {
                                    ContainerInstance* active = panels[panelMap[0]];
                                    const int gridW = active->grid.width > 0 ? active->grid.width : 1;
                                    const int gridH = active->grid.height > 0 ? active->grid.height : 1;
                                    if (ev.key.keysym.sym == SDLK_LEFT || ev.key.keysym.sym == SDLK_a)
                                        packCursorX = (packCursorX + gridW - 1) % gridW;
                                    else if (ev.key.keysym.sym == SDLK_RIGHT || ev.key.keysym.sym == SDLK_d)
                                        packCursorX = (packCursorX + 1) % gridW;
                                    else if (ev.key.keysym.sym == SDLK_UP || ev.key.keysym.sym == SDLK_w)
                                        packCursorY = (packCursorY + gridH - 1) % gridH;
                                    else if (ev.key.keysym.sym == SDLK_DOWN || ev.key.keysym.sym == SDLK_s)
                                        packCursorY = (packCursorY + 1) % gridH;
                                    else if (ev.key.keysym.sym == SDLK_RETURN || ev.key.keysym.sym == SDLK_SPACE)
                                    {
                                        if (packCursorX < active->grid.width && packCursorY < active->grid.height)
                                        {
                                            const auto& slot = active->grid.slots[static_cast<std::size_t>(
                                                packCursorY * active->grid.width + packCursorX)];
                                            if (slot.occupied)
                                                TrySellContainerItem(meta, *active, slot.itemIndex);
                                        }
                                    }
                                }
                            }
                        }

                        renderBackend.BeginFrame();
                        renderBackend.Clear(Color::Black());
                        renderBackend.DrawText("Trade   credits: " + std::to_string(meta.credits), 40.0f, 20.0f, Color::White());
                        renderBackend.DrawText("Tab switch side   Enter buy or sell   Esc back", 40.0f, 44.0f, Color::White());

                        auto paint = [&](const JigsawGrid& grid, const std::vector<JigsawItemInstance>& items,
                            float ox, float oy, int cx, int cy, bool showCursor)
                            {
                                if (!grid.IsValid())
                                    return;
                                constexpr float kCell = 28.0f;
                                for (int y = 0; y < grid.height; ++y)
                                {
                                    for (int x = 0; x < grid.width; ++x)
                                    {
                                        RectF cell{ ox + x * kCell, oy + y * kCell, kCell - 2.0f, kCell - 2.0f };
                                        Color fill{ 0.12f, 0.12f, 0.14f, 1.0f };
                                        const auto& slot = grid.slots[static_cast<std::size_t>(y * grid.width + x)];
                                        if (slot.occupied && slot.itemIndex >= 0
                                            && slot.itemIndex < static_cast<int>(items.size()))
                                        {
                                            const ItemKind kind = items[static_cast<std::size_t>(slot.itemIndex)].kind;
                                            if (kind == ItemKind::FoodRation)
                                                fill = Color{ 0.95f, 0.55f, 0.15f, 1.0f };
                                            else if (kind == ItemKind::HealthPotion)
                                                fill = Color{ 0.1f, 0.85f, 0.85f, 1.0f };
                                            else if (kind == ItemKind::Bandage)
                                                fill = Color{ 0.9f, 0.9f, 0.9f, 1.0f };
                                            else
                                                fill = Color{ 0.7f, 0.7f, 0.3f, 1.0f };
                                        }
                                        renderBackend.DrawFilledRect(cell, fill);
                                        if (showCursor && x == cx && y == cy)
                                        {
                                            RectF mark = cell;
                                            mark.x += 2.0f; mark.y += 2.0f; mark.width -= 4.0f; mark.height -= 4.0f;
                                            renderBackend.DrawFilledRect(mark, Color{ 1.0f, 1.0f, 1.0f, 0.35f });
                                        }
                                    }
                                }
                            };

                        const char* panelTitles[3] = { "Backpack", "Pockets", "Chest rig" };
                        float panelY = 72.0f;
                        for (int p = 0; p < panelCount; ++p)
                        {
                            ContainerInstance* panel = panels[panelMap[p]];
                            renderBackend.DrawText(panelTitles[panelMap[p]], 40.0f, panelY, Color::White());
                            paint(panel->grid, panel->items, 40.0f, panelY + 24.0f,
                                packCursorX, packCursorY, tradeSide == 0 && p == 0);
                            panelY += 24.0f + 28.0f * static_cast<float>(panel->grid.height) + 12.0f;
                        }

                        renderBackend.DrawText(tradeSide == 1 ? "Vendor" : "Vendor (Tab)", 520.0f, 72.0f, Color::White());
                        for (int i = 0; i < static_cast<int>(offers.size()); ++i)
                        {
                            RectF cell{ 520.0f + static_cast<float>(i) * 108.0f, 100.0f, 32.0f, 32.0f };
                            Color fill = Color{ 0.2f, 0.45f, 0.3f, 1.0f };
                            if (offers[static_cast<std::size_t>(i)].kind == ItemKind::HealthPotion)
                                fill = Color{ 0.1f, 0.85f, 0.85f, 1.0f };
                            else if (offers[static_cast<std::size_t>(i)].kind == ItemKind::FoodRation)
                                fill = Color{ 0.95f, 0.55f, 0.15f, 1.0f };
                            else if (offers[static_cast<std::size_t>(i)].kind == ItemKind::Bandage)
                                fill = Color{ 0.9f, 0.9f, 0.9f, 1.0f };
                            renderBackend.DrawFilledRect(cell, fill);
                            if (tradeSide == 1 && i == offerIndex)
                            {
                                RectF mark = cell;
                                mark.x += 2.0f; mark.y += 2.0f; mark.width -= 4.0f; mark.height -= 4.0f;
                                renderBackend.DrawFilledRect(mark, Color{ 1.0f, 1.0f, 1.0f, 0.35f });
                            }
                            renderBackend.DrawText(std::to_string(offers[static_cast<std::size_t>(i)].price),
                                cell.x, 136.0f, Color::White());
                            renderBackend.DrawText(offers[static_cast<std::size_t>(i)].label,
                                cell.x, 154.0f, Color::White());
                        }
                        if (tradeSide == 1 && offerIndex >= 0 && offerIndex < static_cast<int>(offers.size()))
                        {
                            const TradeOffer& selected = offers[static_cast<std::size_t>(offerIndex)];
                            std::string caption = selected.label;
                            caption += " - ";
                            caption += std::to_string(selected.price);
                            renderBackend.DrawText(caption, 520.0f, 180.0f, Color::White());
                        }
                        renderBackend.DrawText("Tab switch side. Arrows move. Enter buy or sell. Esc back.", 40.0f, 640.0f, Color::White());

                        renderBackend.EndFrame();
                        SDL_Delay(16);
                    }
                }
                else if (action == HubUiAction::ShowQuestsStub)
                {
                    int questIndex = 0;
                    bool picking = true;
                    const int traderId = ui.selectedTrader ? static_cast<int>(*ui.selectedTrader) : 0;
                    const HubQuestKind catalog[] = {
                        HubQuestKind::Extract,
                        HubQuestKind::Eliminate,
                        HubQuestKind::FindKey,
                        HubQuestKind::OpenDoor,
                        HubQuestKind::KillBoss,
                        HubQuestKind::RecoverArtifact,
                        HubQuestKind::OpenExit
                    };
                    while (picking && !quitApplication)
                    {
                        HubQuestKind visible[7]{};
                        int visibleCount = 0;
                        for (HubQuestKind kind : catalog)
                        {
                            if (TraderListsQuest(meta, traderId, kind))
                                visible[visibleCount++] = kind;
                        }
                        if (visibleCount == 0)
                            questIndex = 0;
                        else if (questIndex >= visibleCount)
                            questIndex = visibleCount - 1;

                        SDL_Event ev;
                        while (SDL_PollEvent(&ev))
                        {
                            if (ev.type == SDL_QUIT)
                            {
                                quitApplication = true;
                                picking = false;
                            }
                            else if (ev.type == SDL_KEYDOWN)
                            {
                                if (ev.key.keysym.sym == SDLK_ESCAPE)
                                    picking = false;
                                else if (visibleCount > 0 && (ev.key.keysym.sym == SDLK_UP || ev.key.keysym.sym == SDLK_w))
                                    questIndex = (questIndex + visibleCount - 1) % visibleCount;
                                else if (visibleCount > 0 && (ev.key.keysym.sym == SDLK_DOWN || ev.key.keysym.sym == SDLK_s))
                                    questIndex = (questIndex + 1) % visibleCount;
                                else if (visibleCount > 0 && (ev.key.keysym.sym == SDLK_RETURN || ev.key.keysym.sym == SDLK_SPACE))
                                {
                                    const HubQuestKind kind = visible[questIndex];
                                    if (IsQuestAccepted(meta, kind) && IsQuestReady(meta, kind))
                                    {
                                        if (TryTurnInQuest(meta, kind))
                                        {
                                            Zorb::Core::LogInfo(
                                                std::string("[HUB] Quest turned in: ")
                                                + QuestTitle(kind)
                                                + " @ " + QuestGiverName(traderId));
                                        }
                                        else
                                        {
                                            Zorb::Core::LogWarn(
                                                std::string("[HUB] Quest turn-in failed: ")
                                                + QuestTitle(kind));
                                        }
                                    }
                                    else if (!IsQuestAccepted(meta, kind))
                                    {
                                        if (AcceptHubQuest(meta, kind, traderId))
                                        {
                                            Zorb::Core::LogInfo(
                                                std::string("[HUB] Quest accepted: ")
                                                + QuestTitle(kind)
                                                + " @ " + QuestGiverName(traderId));
                                        }
                                        else
                                        {
                                            Zorb::Core::LogWarn(
                                                std::string("[HUB] Quest accept failed: ")
                                                + QuestTitle(kind));
                                        }
                                    }
                                }
                            }
                        }

                        renderBackend.BeginFrame();
                        renderBackend.Clear(Color::Black());
                        std::string header = "Quests - ";
                        header += QuestGiverName(traderId);
                        renderBackend.DrawText(header, 80.0f, 80.0f, Color::White());
                        if (visibleCount == 0)
                        {
                            renderBackend.DrawText("No quests left", 80.0f, 120.0f, Color::White());
                        }
                        else
                        {
                            for (int i = 0; i < visibleCount; ++i)
                            {
                                const HubQuestKind kind = visible[i];
                                std::string line = (i == questIndex) ? "> " : "  ";
                                if (IsQuestAccepted(meta, kind))
                                {
                                    line += QuestGiverName(traderId);
                                    line += ": ";
                                    line += QuestProgressText(meta, kind);
                                }
                                else
                                {
                                    line += QuestTitle(kind);
                                }
                                renderBackend.DrawText(line, 80.0f, 120.0f + i * 24.0f, Color::White());
                            }
                        }
                        renderBackend.DrawText("Enter accept or turn in. Esc back.", 80.0f, 320.0f, Color::White());
                        renderBackend.EndFrame();
                        SDL_Delay(16);
                    }
                }

                if (ui.screen == HubScreenKind::MainMenu)
                {
                    inFlow = false;
                }

                renderBackend.BeginFrame();
                renderBackend.Clear(Color::Black());

                auto size = window.GetSize();
                const float screenW = static_cast<float>(size.width);
                const float screenH = static_cast<float>(size.height);

                const float menuX = screenW * 0.5f - 240.0f;
                const float menuY = screenH * 0.5f - 60.0f;
                const float lineStep = 24.0f;

                Color textColor = Color::White();

                if (ui.screen == HubScreenKind::TradersList)
                {
                    renderBackend.DrawText("Traders", menuX, menuY - lineStep, textColor);

                    if (roster.empty())
                    {
                        renderBackend.DrawText("[ No traders available ]", menuX, menuY, textColor);
                    }
                    else
                    {
                        for (int i = 0; i < static_cast<int>(roster.size()); ++i)
                        {
                            const NpcIdentity& trader = roster[static_cast<std::size_t>(i)];
                            std::string label = std::to_string(i + 1);
                            label += ") ";
                            label += GetNpcDisplayName(trader);

                            if (i == ui.tradersListIndex)
                            {
                                label = "[*" + label + "*]";
                            }
                            else
                            {
                                label = "[ " + label + " ]";
                            }

                            renderBackend.DrawText(label, menuX, menuY + i * lineStep, textColor);
                        }
                    }

                    renderBackend.DrawText("Esc) Back", menuX, menuY + static_cast<float>(roster.size()) * lineStep, textColor);
                    renderBackend.DrawText("Arrows select. Enter open. Esc back.", menuX, menuY + static_cast<float>(roster.size() + 2) * lineStep, textColor);
                }
                else if (ui.screen == HubScreenKind::TraderEntry)
                {
                    const NpcIdentity* trader = nullptr;
                    if (ui.selectedTrader.has_value())
                    {
                        trader = FindTraderById(ui.selectedTrader.value());
                    }

                    std::string header = "Trader: ";
                    header += trader ? GetNpcDisplayName(*trader) : "<unknown>";
                    renderBackend.DrawText(header, menuX, menuY - lineStep, textColor);

                    auto entryLabel = [&](int idx, const char* label) -> std::string
                        {
                            if (idx == ui.traderEntryIndex)
                            {
                                std::string s = "[*";
                                s += label;
                                s += "*]";
                                return s;
                            }
                            std::string s = "[ ";
                            s += label;
                            s += " ]";
                            return s;
                        };

                    renderBackend.DrawText(entryLabel(0, "Trade"), menuX, menuY + 0 * lineStep, textColor);
                    renderBackend.DrawText(entryLabel(1, "Quests"), menuX, menuY + 1 * lineStep, textColor);
                    renderBackend.DrawText(entryLabel(2, "Back (Esc)"), menuX, menuY + 2 * lineStep, textColor);
                    renderBackend.DrawText("Arrows select. Enter open. Esc back.", menuX, menuY + 4 * lineStep, textColor);
                }

                renderBackend.EndFrame();

                SDL_Delay(16);
            }
        };

    auto RunLocationSubmenu = [&](int& missionIndex) -> bool
        {
            bool inSubmenu = true;
            if (missionIndex < 0 || missionIndex >= static_cast<int>(missions.size()))
                missionIndex = 0;

            while (inSubmenu && !quitApplication)
            {
                SDL_Event e;
                while (SDL_PollEvent(&e))
                {
                    if (e.type == SDL_QUIT)
                    {
                        quitApplication = true;
                        return false;
                    }

                    if (e.type == SDL_KEYDOWN)
                    {
                        switch (e.key.keysym.sym)
                        {
                        case SDLK_UP:
                        case SDLK_w:
                            missionIndex--;
                            if (missionIndex < 0)
                                missionIndex = static_cast<int>(missions.size()) - 1;
                            break;

                        case SDLK_DOWN:
                        case SDLK_s:
                            missionIndex++;
                            if (missionIndex >= static_cast<int>(missions.size()))
                                missionIndex = 0;
                            break;

                        case SDLK_RETURN:
                        case SDLK_SPACE:
                            inSubmenu = false;
                            break;

                        case SDLK_F3:
                            if (g_debugOverlayState)
                            {
                                bool newVisible = !g_debugOverlayState->IsVisible();
                                g_debugOverlayState->SetVisible(newVisible);
                            }
                            break;

                        case SDLK_ESCAPE:
                            inSubmenu = false;
                            break;
                        default:
                            break;
                        }
                    }
                }

                const MissionDescriptor& m = missions[static_cast<std::size_t>(missionIndex)];
                std::string title = "Zorb Demo - Hub | Choose location: ";
                title += (m.name ? m.name : "<unknown>");
                title += "  (Up/Down: change, Enter: confirm, Esc: back)";
                window.SetTitle(title);

                renderBackend.BeginFrame();
                renderBackend.Clear(Color::Black());

                auto size = window.GetSize();
                const float screenW = static_cast<float>(size.width);
                const float screenH = static_cast<float>(size.height);

                const float listX = screenW * 0.5f - 240.0f;
                float       listY = screenH * 0.5f - 40.0f;
                const float lineStep = 24.0f;

                Color textColor = Color::White();

                for (int i = 0; i < static_cast<int>(missions.size()); ++i)
                {
                    const MissionDescriptor& mi = missions[static_cast<std::size_t>(i)];
                    std::string label;
                    if (i == missionIndex)
                    {
                        label = "[*";
                        label += (mi.name ? mi.name : "<unknown>");
                        label += "*]";
                    }
                    else
                    {
                        label = "[ ";
                        label += (mi.name ? mi.name : "<unknown>");
                        label += " ]";
                    }

                    renderBackend.DrawText(label,
                        listX,
                        listY + static_cast<float>(i) * lineStep,
                        textColor);
                }
                renderBackend.DrawText("Arrows change location. Enter confirm. Esc back.", listX, listY + static_cast<float>(missions.size() + 1) * lineStep, textColor);

                if (g_debugOverlayState && g_debugOverlayRenderer &&
                    g_debugOverlayState->IsVisible())
                {
                    g_debugOverlayState->Clear();

                    RaidConfig hubCfg{};
                    hubCfg.mission = m;
                    hubCfg.loadout = loadout;

                    FillExtractionOverlay(*g_debugOverlayState, meta, &hubCfg);

                    RectF bgRect{ 4.0f, 4.0f, 420.0f, 220.0f };
                    Color bg{ 0.0f, 0.0f, 0.0f, 0.7f };
                    renderBackend.DrawFilledRect(bgRect, bg);
                    g_debugOverlayRenderer->Render(*g_debugOverlayState);
                }

                renderBackend.EndFrame();

                SDL_Delay(16);
            }

            return !quitApplication;
        };

    const std::vector<NpcIdentity> tradersRoster = BuildHubTradersRoster();

    int menuIndex = 0;                 // 0..5
    const int menuCount = 6;
    bool inMenu = true;

    while (inMenu && !quitApplication)
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
            {
                quitApplication = true;
                return false;
            }

            if (e.type == SDL_KEYDOWN)
            {
                switch (e.key.keysym.sym)
                {
                case SDLK_UP:
                case SDLK_w:
                    menuIndex--;
                    if (menuIndex < 0) menuIndex = menuCount - 1;
                    break;

                case SDLK_DOWN:
                case SDLK_s:
                    menuIndex++;
                    if (menuIndex >= menuCount) menuIndex = 0;
                    break;

                case SDLK_RETURN:
                case SDLK_SPACE:
                {
                    switch (menuIndex)
                    {
                    case 0: // view stash
                        LogStashSummary(meta);
                        ShowStashScreen(meta, loadout);
                        break;

                    case 1: // view loadout
                        LogLoadoutSummary(loadout);
                        ShowLoadoutScreen(loadout);
                        break;

                    case 2: // choose location
                        if (!RunLocationSubmenu(selectedMissionIndex))
                            return false;
                        break;

                    case 3: // start raid
                        return true;

                    case 4: // traders
                        RunTradersFlow(tradersRoster);
                        break;

                    case 5: // quit
                        return false;
                    }
                    break;
                }

                case SDLK_F3:
                    if (g_debugOverlayState)
                    {
                        bool newVisible = !g_debugOverlayState->IsVisible();
                        g_debugOverlayState->SetVisible(newVisible);
                    }
                    break;

                case SDLK_F5:
                {
                    RpgStateBundle rpgBundle{};
                    rpgBundle.attributes = rpgAttrs;
                    rpgBundle.progression = rpgProg;
                    rpgBundle.ownedPerks = rpgPerks;

                    const char* kSavePath = "zorb_demo_meta.sav";
                    if (!Zorb::Gameplay::SaveMetaToFile(
                        meta,
                        runMetadata,
                        rpgBundle,
                        loadout,
                        kSavePath))
                    {
                        Zorb::Core::ReportCritical(
                            std::string("Meta save FAILED (") + kSavePath + "); continuing without save");
                    }
                    else
                    {
                        Zorb::Core::LogInfo(std::string("[HUB] Meta save OK (") + kSavePath + ")");
                    }
                    break;
                }

                case SDLK_F9:
                {
                    RpgStateBundle rpgBundle{};
                    rpgBundle.attributes = rpgAttrs;
                    rpgBundle.progression = rpgProg;
                    rpgBundle.ownedPerks = rpgPerks;

                    const char* kSavePath = "zorb_demo_meta.sav";
                    if (!Zorb::Gameplay::LoadMetaFromFile(
                        meta,
                        runMetadata,
                        rpgBundle,
                        loadout,
                        kSavePath))
                    {
                        Zorb::Core::ReportCritical(
                            std::string("Meta load FAILED (") + kSavePath + "); keeping current meta");
                    }
                    else
                    {
                        rpgAttrs = rpgBundle.attributes;
                        rpgProg = rpgBundle.progression;
                        rpgPerks = rpgBundle.ownedPerks;
                        Zorb::Core::LogInfo(std::string("[HUB] Meta load OK (") + kSavePath + ")");
                    }
                    break;
                }

                case SDLK_ESCAPE:
                    return false;

                default:
                    break;
                }
            }
        }

        const MissionDescriptor& mission =
            missions[static_cast<std::size_t>(
                std::clamp(selectedMissionIndex, 0, static_cast<int>(missions.size()) - 1))];

        auto menuLabel = [&](int idx, const char* label) -> std::string
            {
                if (idx == menuIndex)
                {
                    std::string s = "[*";
                    s += label;
                    s += "*]";
                    return s;
                }
                std::string s = "[ ";
                s += label;
                s += " ]";
                return s;
            };

        std::string title = "Zorb Demo - Hub | ";
        title += menuLabel(0, "Stash");
        title += "  ";
        title += menuLabel(1, "Loadout");
        title += "  ";
        title += menuLabel(2, "Location");
        title += "  ";
        title += menuLabel(3, "Start raid");
        title += "  ";
        title += menuLabel(4, "Traders");
        title += "  ";
        title += menuLabel(5, "Quit");
        title += "   | Current location: ";
        title += (mission.name ? mission.name : "<unknown>");

        window.SetTitle(title);

        renderBackend.BeginFrame();
        renderBackend.Clear(Color::Black());

        auto size = window.GetSize();
        const float screenW = static_cast<float>(size.width);
        const float screenH = static_cast<float>(size.height);

        const float lineStep = 28.0f;
        const float blockHeight = 6.0f * lineStep;
        const float menuX = screenW * 0.5f - 110.0f;
        const float menuY = screenH * 0.5f - blockHeight * 0.5f;
        const char* hubTitle = "Zorb Engine Demo Survival";
        const float titleX = screenW * 0.5f - 150.0f;

        Color textColor = Color::White();
        renderBackend.DrawText(hubTitle, titleX, menuY - 56.0f, Color{ 0.95f, 0.85f, 0.4f, 1.0f });

        renderBackend.DrawText(menuLabel(0, "Stash"), menuX, menuY + 0 * lineStep, textColor);
        renderBackend.DrawText(menuLabel(1, "Loadout"), menuX, menuY + 1 * lineStep, textColor);
        renderBackend.DrawText(menuLabel(2, "Location"), menuX, menuY + 2 * lineStep, textColor);
        renderBackend.DrawText(menuLabel(3, "Start raid"), menuX, menuY + 3 * lineStep, textColor);
        renderBackend.DrawText(menuLabel(4, "Traders"), menuX, menuY + 4 * lineStep, textColor);
        renderBackend.DrawText(menuLabel(5, "Quit"), menuX, menuY + 5 * lineStep, textColor);
        renderBackend.DrawText("Credits: " + std::to_string(meta.credits), menuX, menuY + 7 * lineStep, textColor);
        renderBackend.DrawText("Arrows select. Enter open. Esc back.", menuX, menuY + 9 * lineStep, textColor);

        if (g_debugOverlayState && g_debugOverlayRenderer &&
            g_debugOverlayState->IsVisible())
        {
            g_debugOverlayState->Clear();

            RaidConfig hubCfg{};
            hubCfg.mission = mission;
            hubCfg.loadout = loadout;

            FillExtractionOverlay(*g_debugOverlayState, meta, &hubCfg);

            RectF bgRect;
            bgRect.x = 4.0f;
            bgRect.y = 4.0f;
            bgRect.width = 420.0f;
            bgRect.height = 220.0f;

            Color bgColor;
            bgColor.r = 0.0f;
            bgColor.g = 0.0f;
            bgColor.b = 0.0f;
            bgColor.a = 0.7f;

            renderBackend.DrawFilledRect(bgRect, bgColor);
            g_debugOverlayRenderer->Render(*g_debugOverlayState);
        }

        renderBackend.EndFrame();

        SDL_Delay(16);
    }

    return !quitApplication;
}

static bool RunHubSession(
    DemoWindowAdapter& window,
    SDL2RenderBackend& renderBackend,
    bool& quitApplication,
    ExtractionMetaState& meta,
    RaidLoadout& loadout,
    std::vector<MissionDescriptor>& missions,
    int& selectedMissionIndex,
    RunMetadata& runMetadata,
    RpgAttributes& rpgAttrs,
    RpgProgression& rpgProg,
    OwnedPerks& rpgPerks,
    RaidConfig& outRaidConfig)
{

    const bool startRaid = RunHubMenuScreen(
        window,
        renderBackend,
        quitApplication,
        meta,
        loadout,
        missions,
        selectedMissionIndex,
        runMetadata,
        rpgAttrs,
        rpgProg,
        rpgPerks);

    if (!startRaid || quitApplication)
    {
        return false;
    }

    outRaidConfig = RaidConfig{};
    if (!missions.empty())
    {
        const int clampedIndex = std::clamp(
            selectedMissionIndex,
            0,
            static_cast<int>(missions.size()) - 1);
        outRaidConfig.mission = missions[static_cast<std::size_t>(clampedIndex)];
    }
    outRaidConfig.loadout = loadout;

    return true;
}

int Zorb::Demo::RunExtractionDemo(
    SDL_Window* sdlWindow,
    int windowWidth,
    int windowHeight)
{
    DemoWindowAdapter demoWindow(
        sdlWindow,
        windowWidth,
        windowHeight);

    SDL2RenderBackend renderBackend(sdlWindow);

    SDLAudioBackend audioBackend;

    SDL2InputSource inputSource;
    Zorb::Input::EdgeInputSource edgeInput(&inputSource);

    const SoundId kPlayerHitSound{ 1 };
    const SoundId kEnemyHitSound{ 2 };
    const SoundId kPlayerDeathSound{ 3 };

    WorldTime worldTime;
    worldTime.SetMaxDeltaSeconds(0.1f);

    DebugOverlayState debugOverlayState;
    DebugOverlayRenderer debugOverlayRenderer(renderBackend,
        8.0f,   // originX
        8.0f,   // originY
        16.0f); // lineHeight
    bool debugOverlayTogglePrev = false;

    g_debugOverlayState = &debugOverlayState;
    g_debugOverlayRenderer = &debugOverlayRenderer;

    auto MakeBaseRpgAttributes = []() -> RpgAttributes
        {
            RpgAttributes a{};
            a.strength = 5;
            a.dexterity = 5;
            a.intellect = 5;
            a.constitution = 5;
            a.luck = 5;
            return a;
        };

    auto MakeBaseRpgProgression = []() -> RpgProgression
        {
            RpgProgression p{};
            p.level = 1;
            p.currentXp = 0;
            p.xpToNext = RpgProgression::ComputeXpToNext(1);
            p.attributePoints = 0;
            p.perkPoints = 0;
            return p;
        };

    RpgAttributes  rpgStateAttrs = MakeBaseRpgAttributes();
    RpgProgression rpgStateProg = MakeBaseRpgProgression();
    OwnedPerks     rpgStatePerks{}; // empty at start of run

    PerkDatabase perkDb;

    RunMetadata runMetadata(
        0u,
        static_cast<std::uint32_t>(SDL_GetTicks() & 0xFFFFFFFFu));

    ExtractionMetaState extractionMeta{};
    InitializeStash(extractionMeta.stash, 10, 10);
    {
        const ItemKind starter[] = {
            ItemKind::HealthPotion,
            ItemKind::FoodRation,
            ItemKind::WaterBottle,
            ItemKind::Bandage
        };
        for (ItemKind kind : starter)
        {
            JigsawItemInstance inst{};
            inst.kind = kind;
            inst.shape = GetShapeForItemKind(kind);
            int x = 0;
            int y = 0;
            if (!FindFreeSpot(extractionMeta.stash.grid, inst, x, y))
                continue;
            extractionMeta.stash.items.push_back(inst);
            const int index = static_cast<int>(extractionMeta.stash.items.size()) - 1;
            if (!Place(extractionMeta.stash.grid, extractionMeta.stash.items, index, x, y))
                extractionMeta.stash.items.pop_back();
        }
    }
    Health       hubHealth{ 100, 100 };
    StatusEffects hubStatus{};
    bool          hubHealthInitialized = false;

    std::vector<MissionDescriptor> hubMissions;
    BuildDefaultMissionList(hubMissions);
    int hubSelectedMissionIndex = 0;

    RaidLoadout hubLoadout = MakeEmptyRaidLoadout();
    TryEquipItem(hubLoadout, EquipmentSlotType::PrimaryWeapon, ItemKind::AK47);
    TryEquipItem(hubLoadout, EquipmentSlotType::SecondaryWeapon, ItemKind::Colt1911);
    TryEquipItem(hubLoadout, EquipmentSlotType::MeleeWeapon, ItemKind::Sword);
    TryEquipItem(hubLoadout, EquipmentSlotType::Backpack, ItemKind::Backpack_5x5);
    hubLoadout.activeWeaponSlot = EquipmentSlotType::PrimaryWeapon;

    bool quitApplication = false;

    RaidConfig raidConfig{};

    while (!quitApplication)
    {
        debugOverlayState.SetVisible(false);
        debugOverlayTogglePrev = false;

        const bool startRaid = RunHubSession(
            demoWindow,
            renderBackend,
            quitApplication,
            extractionMeta,
            hubLoadout,
            hubMissions,
            hubSelectedMissionIndex,
            runMetadata,
            rpgStateAttrs,
            rpgStateProg,
            rpgStatePerks,
            raidConfig);

        if (!startRaid || quitApplication)
        {
            break;
        }

        demoWindow.SetTitle("Zorb Engine Demo - Survival Slice");

        runMetadata.AdvanceDepth();

        Zorb::Core::RaidDiceRoll raidRoll{};
        RaidDiceModifierBreakdown diceMods{};
        int effectiveTotal = 0;
        Zorb::Core::RaidScenarioTier scenarioTier{};
        Zorb::Core::RaidModifiers raidMods{};

        bool proceed = Zorb::Demo::RunPreRaidDiceGate(
            demoWindow,
            renderBackend,
            quitApplication,
            raidConfig,
            runMetadata,
            perkDb,
            rpgStatePerks,
            raidRoll,
            diceMods,
            effectiveTotal,
            scenarioTier,
            raidMods);

        if (!proceed || quitApplication)
        {
            break;
        }

        Zorb::Demo::LogRaidStart(
            runMetadata,
            raidConfig,
            raidRoll,
            diceMods,
            effectiveTotal,
            scenarioTier);

        StashTransferResult transfer{};

        RaidOutcome outcome = Zorb::Demo::RunRaidSession(
            demoWindow,
            windowWidth,
            windowHeight,
            renderBackend,
            audioBackend,
            edgeInput,
            debugOverlayState,
            debugOverlayRenderer,
            quitApplication,
            extractionMeta,
            raidConfig,
            runMetadata,
            worldTime,
            raidRoll,
            diceMods,
            effectiveTotal,
            scenarioTier,
            raidMods,
            rpgStateAttrs,
            rpgStateProg,
            rpgStatePerks,
            hubHealth,
            hubStatus,
            hubHealthInitialized,
            transfer);

        if (quitApplication)
        {
            break;
        }
    }

    return 0;
}