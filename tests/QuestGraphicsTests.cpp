#include "TestSupport.h"

#include "../src/Graphics/Graphics.h"
#include "../src/Player/Player.h"
#include "../src/Quest/QuestSystem.h"
#include "../src/Quest/QuestPresentationState.h"
#include "../src/World/World.h"

#include <algorithm>
#include <iostream>
#include <memory>

struct GraphicsTestAccess
{
    static SDL_Renderer* Renderer(Graphics& graphics) { return graphics.renderer; }
    static SDL_Window* Window(Graphics& graphics) { return graphics.window; }
    static void DrawQuest(Graphics& graphics, const Player& player)
    {
        graphics.DrawQuestPanel(player);
    }
    static void DrawSkills(Graphics& graphics, const Player& player)
    {
        graphics.DrawSkills(player);
    }
    static void DrawInventory(Graphics& graphics, const Inventory& inventory)
    {
        graphics.DrawInventory(inventory);
    }
    static void DrawQuestRows(Graphics& graphics,
        const std::vector<QuestPresentation>& quests)
    {
        graphics.DrawQuestRows(quests);
    }
};

namespace
{
bool IsInside(const SDL_FRect &bounds, const SDL_FPoint &point)
{
    return point.x >= bounds.x && point.x < bounds.x + bounds.w &&
        point.y >= bounds.y && point.y < bounds.y + bounds.h;
}

bool IsInside(const SDL_FRect &outer, const SDL_FRect &inner)
{
    return inner.x >= outer.x && inner.y >= outer.y &&
        inner.x + inner.w <= outer.x + outer.w &&
        inner.y + inner.h <= outer.y + outer.h;
}

bool Overlaps(const SDL_FRect &left, const SDL_FRect &right)
{
    return left.x < right.x + right.w && left.x + left.w > right.x &&
        left.y < right.y + right.h && left.y + left.h > right.y;
}

struct Pixel
{
    Uint8 red = 0;
    Uint8 green = 0;
    Uint8 blue = 0;
    Uint8 alpha = 0;
};

Pixel ReadPixel(SDL_Surface* surface, int x, int y)
{
    Pixel pixel;
    SDL_ReadSurfacePixel(
        surface, x, y,
        &pixel.red, &pixel.green, &pixel.blue, &pixel.alpha);
    return pixel;
}

bool HasYellowText(SDL_Surface* surface, const SDL_FPoint& origin)
{
    for (int y = static_cast<int>(origin.y); y < static_cast<int>(origin.y) + 9; ++y)
        for (int x = static_cast<int>(origin.x); x < static_cast<int>(origin.x) + 145; ++x)
        {
            const Pixel pixel = ReadPixel(surface, x, y);
            if (pixel.red == 255 && pixel.green == 215 && pixel.blue == 100)
                return true;
        }
    return false;
}

int CountPixelsDifferentFrom(
    SDL_Surface* surface,
    const SDL_FRect& region,
    const Pixel& background)
{
    int changed = 0;
    for (int y = static_cast<int>(region.y);
         y < static_cast<int>(region.y + region.h); ++y)
        for (int x = static_cast<int>(region.x);
             x < static_cast<int>(region.x + region.w); ++x)
        {
            const Pixel pixel = ReadPixel(surface, x, y);
            if (pixel.red != background.red ||
                pixel.green != background.green ||
                pixel.blue != background.blue)
                ++changed;
        }
    return changed;
}

bool SameColor(const Pixel &a, const Pixel &b)
{
    return a.red == b.red && a.green == b.green && a.blue == b.blue;
}

// Generate the expected glyph mask with SDL itself, then compare against
// pixels already captured from the full game renderer.
bool HasFullText(SDL_Renderer *renderer, SDL_Surface *frame, SDL_FPoint origin,
    const std::string &text, const Pixel &ink)
{
    if (!frame) return false;
    constexpr int glyphSize = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    const int width = static_cast<int>(text.size()) * glyphSize;
    const int x0 = static_cast<int>(origin.x);
    const int y0 = static_cast<int>(origin.y);
    if (x0 < 0 || y0 < 0 || x0 + width > frame->w || y0 + glyphSize > frame->h)
        return false;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, ink.red, ink.green, ink.blue, 255);
    if (!SDL_RenderDebugText(renderer, 0, 0, text.c_str())) return false;
    const SDL_Rect area{0, 0, width, glyphSize};
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> reference(
        SDL_RenderReadPixels(renderer, &area), SDL_DestroySurface);
    if (!reference) return false;
    bool painted = false;
    for (int y = 0; y < glyphSize; ++y)
        for (int x = 0; x < width; ++x)
            if (SameColor(ReadPixel(reference.get(), x, y), ink))
            {
                if (!SameColor(ReadPixel(frame, x0 + x, y0 + y), ink)) return false;
                painted = true;
            }
    return painted;
}

void SelectTab(Graphics &graphics, std::size_t index)
{
    const SDL_FRect tab = graphics.GetSidePanelLayout().tabBounds.at(index);
    graphics.HandleSidePanelClick(tab.x + tab.w / 2.0f, tab.y + tab.h / 2.0f);
}

void CheckQuestFullRender(TestContext &test, Graphics &graphics)
{
    auto *renderer = GraphicsTestAccess::Renderer(graphics);
    World world(79U);
    const int playerID = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
    auto *player = dynamic_cast<Player *>(world.GetEntityByID(playerID));
    test.Expect(player != nullptr, "Full Quest render has a real World player");
    if (!player) return;
    if (graphics.IsSidePanelOpen()) SelectTab(graphics, 1);
    test.Expect(!graphics.IsSidePanelOpen(), "Full render starts from a collapsed Quest tab");

    const auto tab = graphics.GetSidePanelLayout().tabBounds.at(1);
    SDL_Event click{};
    click.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    click.button.button = SDL_BUTTON_LEFT;
    click.button.windowID = SDL_GetWindowID(GraphicsTestAccess::Window(graphics));
    click.button.clicks = 1;
    const bool positioned = SDL_RenderCoordinatesToWindow(renderer,
        tab.x + tab.w / 2.0f, tab.y + tab.h / 2.0f, &click.button.x, &click.button.y);
    test.Expect(positioned && SDL_PushEvent(&click), "Queue a real Quest tab click");
    bool running = true;
    graphics.ProcessEvents(running, &world);
    test.Expect(graphics.BuildQuestPanelView(*player).visible, "Client dispatch opens the Quests tab");

    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> target(
        SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
            SDL_TEXTUREACCESS_TARGET, 1280, 720), SDL_DestroyTexture);
    test.Expect(target && SDL_SetRenderTarget(renderer, target.get()), "Create a full-frame SDL target");
    if (!target || SDL_GetRenderTarget(renderer) != target.get()) return;

    const auto draw = [&]
    {
        graphics.Render(world.GetMap(), world.GetEntities(), world.GetResources(), world.GetStations(),
            world.GetGroundItems(), world.GetMeleeCombatFeedbacks(), player->GetPosition().GetX(),
            player->GetPosition().GetY(), player->GetInventory(), player->GetEquipment(), *player, nullptr);
        return std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(renderer, nullptr), SDL_DestroySurface);
    };
    const auto stage = [&](QuestState state, int progress)
    {
        return QuestSystem::TryRestore(player->GetQuestJournal(), {
            {QuestId::GATHERING_BASICS, state, progress},
            {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0},
            {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0},
            {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0},
            {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0},
            {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}});
    };
    constexpr Pixel white{255, 255, 255};
    test.Expect(stage(QuestState::ACTIVE, 6), "Stage active Gathering Basics");
    const auto active = draw();
    test.Expect(HasFullText(renderer, active.get(), graphics.BuildQuestPanelView(*player).progressPosition,
        "Gather normal Logs: 6 / 10", white), "Full render keeps the active progress counter");

    test.Expect(stage(QuestState::READY_TO_COMPLETE, 10), "Stage ready Gathering Basics");
    const auto ready = draw();
    const auto view = graphics.BuildQuestPanelView(*player);
    test.Expect(HasFullText(renderer, ready.get(), view.statePosition,
        "READY | TUTORIAL | 10 Coins", white), "Full render shows all of the ready quest's reward");
    test.Expect(HasFullText(renderer, ready.get(), view.progressPosition,
        "Return to Mara Vale", white), "Ready quest still explains where to claim the reward");
    QuestPresentationState journal;
    journal.Synchronize(player->GetQuestJournal());
    const auto rows = graphics.BuildQuestRowLayout(journal.GetQuests());
    const auto fangs = std::find_if(rows.begin(), rows.end(), [](const auto &row)
    {
        return row.quest.id == QuestId::FANGS_AT_THE_GATE;
    });
    test.Expect(fangs != rows.end() && HasFullText(renderer, ready.get(), fangs->statePosition,
        "AVAILABLE | MAIN | 5 Cooked meat", white), "Full render includes the full Fangs reward name");

    test.Expect(stage(QuestState::COMPLETED, 10), "Stage completed Gathering Basics");
    const auto completed = draw();
    constexpr Pixel noticeInk{115, 205, 130};
    // 32 eight-pixel cells and 12px on each side of the right-aligned box.
    test.Expect(HasFullText(renderer, completed.get(), {672.0f, 34.0f},
        "Quest complete: Gathering Basics", noticeInk), "Completion notice paints every glyph inside its panel");
    bool overflow = false;
    if (completed)
        for (int y = 34; y < 42; ++y)
            for (int x = 940; x < 956; ++x)
                overflow |= SameColor(ReadPixel(completed.get(), x, y), noticeInk);
    test.Expect(completed && SameColor(ReadPixel(completed.get(), 939, 22), noticeInk) && !overflow,
        "Completion notice keeps its right edge and never paints notice text beyond it");
    SDL_SetRenderTarget(renderer, nullptr);
}
}

int main()
{
    TestContext test;
    Graphics graphics;
    Player player(100, PlayerInitializationMode::EMPTY);

    const SDL_FRect panel = graphics.GetSidePanelRectangle();
    test.ExpectNear(panel.x, 930.0f, 0.001f, "Quest panel uses refreshed side-panel X");
    test.ExpectNear(panel.y, 352.0f, 0.001f, "Quest panel uses established side-panel Y");
    test.ExpectNear(panel.w, 330.0f, 0.001f, "Quest panel uses readable side-panel width");
    test.ExpectNear(panel.h, 348.0f, 0.001f, "Quest panel uses established side-panel height");

    SelectTab(graphics, 1);
    auto view = graphics.BuildQuestPanelView(player);
    test.Expect(view.visible, "Quest content is selected only through the QU tab");
    test.Expect(view.heading == "QUESTS" && view.title == "Gathering Basics",
                "Quest panel has the expected heading and title");
    test.Expect(IsInside(view.bounds, view.headingPosition) &&
                    IsInside(view.bounds, view.titlePosition) &&
                    IsInside(view.bounds, view.statePosition) &&
                    IsInside(view.bounds, view.progressPosition),
                "Every quest text origin lies inside the side panel");
    test.Expect(IsInside(view.contentBounds, view.headingPosition) &&
                    IsInside(view.contentBounds, view.titlePosition) &&
                    IsInside(view.contentBounds, view.statePosition) &&
                    IsInside(view.contentBounds, view.progressPosition),
                "Every quest text origin lies inside the shared content bounds");
    test.Expect(view.state == "AVAILABLE" &&
                    view.progress == "Start: Speak to Mara Vale",
                "Available quest has a clear label");
    SelectTab(graphics, 1);
    test.Expect(!graphics.IsSidePanelOpen() &&
                    !graphics.BuildQuestPanelView(player).visible,
                "Clicking the active tab collapses the side panel");
    SelectTab(graphics, 1);
    test.Expect(graphics.IsSidePanelOpen() &&
                    graphics.BuildQuestPanelView(player).visible,
                "Clicking a collapsed tab restores only that panel");

    QuestSystem::TryRestore(player.GetQuestJournal(), {{QuestId::GATHERING_BASICS, QuestState::ACTIVE, 0}, {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0}, {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0}, {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0}, {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0}, {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}});
    view = graphics.BuildQuestPanelView(player);
    test.Expect(view.state == "ACTIVE" && view.progress == "Gather normal Logs: 0 / 10",
                "Active quest displays authoritative zero progress");
    QuestSystem::TryRestore(player.GetQuestJournal(), {{QuestId::GATHERING_BASICS, QuestState::ACTIVE, 6}, {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0}, {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0}, {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0}, {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0}, {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}});
    view = graphics.BuildQuestPanelView(player);
    test.Expect(view.progress == "Gather normal Logs: 6 / 10",
                "Active quest displays authoritative updated progress");

    QuestSystem::TryRestore(player.GetQuestJournal(), {{QuestId::GATHERING_BASICS, QuestState::READY_TO_COMPLETE, 10}, {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0}, {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0}, {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0}, {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0}, {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}});
    view = graphics.BuildQuestPanelView(player);
    test.Expect(view.state == "READY TO COMPLETE" &&
                    view.progress == "Return to Mara Vale" &&
                    player.GetQuestJournal().TryGet(QuestId::GATHERING_BASICS)->progress == 10,
                "Ready quest has a clear completion label");

    QuestSystem::TryRestore(player.GetQuestJournal(), {{QuestId::GATHERING_BASICS, QuestState::COMPLETED, 10}, {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0}, {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0}, {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0}, {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0}, {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}});
    view = graphics.BuildQuestPanelView(player);
    test.Expect(view.state == "AVAILABLE" &&
                    view.title == "Mining Basics" &&
                    view.progress == "Start: Speak to Mara Vale",
                "Completed quest history no longer hides the next available goal");

    SelectTab(graphics, 0);
    test.Expect(!graphics.BuildQuestPanelView(player).visible,
                "Switching to Skills hides quest content");
    SelectTab(graphics, 2);
    test.Expect(!graphics.BuildQuestPanelView(player).visible,
                "Switching to Inventory hides quest content");
    SelectTab(graphics, 1);
    test.Expect(graphics.BuildQuestPanelView(player).visible,
                "Switching back to Quests restores quest content without tab leakage");

    QuestSystem::TryRestore(player.GetQuestJournal(), {
        {QuestId::GATHERING_BASICS, QuestState::ACTIVE, 6},
        {QuestId::MINING_BASICS, QuestState::ACTIVE, 3},
        {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0},
        {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0}, {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0}, {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}});
    QuestPresentationState authoritativePresentation;
    authoritativePresentation.Synchronize(player.GetQuestJournal());
    const auto productionRows = graphics.BuildQuestRowLayout(
        authoritativePresentation.GetQuests());
    test.Expect(productionRows.size() == 6 &&
                    productionRows[0].quest.id == QuestId::GATHERING_BASICS &&
                    productionRows[0].quest.progress == 6 &&
                    productionRows[1].quest.id == QuestId::MINING_BASICS &&
                    productionRows[1].quest.progress == 3 &&
                    Graphics::GetQuestProgressLabel(productionRows[1].quest) ==
                        "Gather Copper ore: 3 / 5" &&
                    !Overlaps(productionRows[0].bounds, productionRows[1].bounds) &&
                    !productionRows.back().clipped,
                "Production Quest panel keeps the full starter arc visible");

    const std::vector<QuestPresentation> syntheticQuests{
        {static_cast<QuestId>(10), QuestState::AVAILABLE, 0, 10,
            "Available Quest", "Logs"},
        {static_cast<QuestId>(11), QuestState::ACTIVE, 6, 10,
            "Active Quest", "Logs"},
        {static_cast<QuestId>(12), QuestState::READY_TO_COMPLETE, 10, 10,
            "Ready Quest", "Logs"},
        {static_cast<QuestId>(13), QuestState::COMPLETED, 10, 10,
            "Completed Quest", "Logs"},
        {static_cast<QuestId>(14), QuestState::ACTIVE, 2, 10,
            "Fifth Quest", "Logs"},
        {static_cast<QuestId>(15), QuestState::ACTIVE, 3, 10,
            "Sixth Quest", "Logs"},
        {static_cast<QuestId>(16), QuestState::ACTIVE, 4, 10,
            "Overflow Quest", "Logs"}};
    const auto syntheticRows = graphics.BuildQuestRowLayout(syntheticQuests);
    bool retainedOrder = syntheticRows.size() == syntheticQuests.size();
    bool insideContent = true;
    bool disjoint = true;
    bool consistentSpacing = true;
    for (std::size_t index = 0; index < syntheticRows.size(); ++index)
    {
        retainedOrder = retainedOrder &&
            syntheticRows[index].quest.id == syntheticQuests[index].id;
        insideContent = insideContent &&
            IsInside(view.contentBounds, syntheticRows[index].bounds);
        if (index > 0)
        {
            disjoint = disjoint && !Overlaps(
                syntheticRows[index - 1].bounds, syntheticRows[index].bounds);
            consistentSpacing = consistentSpacing &&
                syntheticRows[index].originY -
                    syntheticRows[index - 1].originY == 48.0f;
        }
    }
    test.Expect(retainedOrder,
                "Synthetic quest rows retain deterministic catalogue order");
    test.Expect(disjoint && consistentSpacing,
                "Synthetic quest rows are distinct with consistent spacing");
    test.Expect(insideContent && !syntheticRows[0].clipped &&
                    !syntheticRows[4].clipped && !syntheticRows[5].clipped &&
                    syntheticRows[6].clipped,
                "Six compact rows fit while later overflow remains clipped");
    test.Expect(Graphics::GetQuestStateLabel(QuestState::AVAILABLE) == "AVAILABLE" &&
                    Graphics::GetQuestStateLabel(QuestState::ACTIVE) == "ACTIVE" &&
                    Graphics::GetQuestStateLabel(QuestState::READY_TO_COMPLETE) ==
                        "READY TO COMPLETE" &&
                    Graphics::GetQuestStateLabel(QuestState::COMPLETED) == "COMPLETED" &&
                    Graphics::GetQuestProgressLabel(syntheticQuests[1]) ==
                        "Logs: 6 / 10" &&
                    Graphics::GetQuestCategoryLabel(QuestCategory::MAIN) ==
                        "MAIN" &&
                    Graphics::GetQuestCategoryLabel(QuestCategory::TUTORIAL) ==
                        "TUTORIAL",
                "Runtime row labels cover every visible quest state");

    Graphics nativeGraphics;
    if (nativeGraphics.Initialize())
    {
        SDL_Renderer* renderer = GraphicsTestAccess::Renderer(nativeGraphics);
        int outputWidth = 0;
        int outputHeight = 0;
        int logicalWidth = 0;
        int logicalHeight = 0;
        SDL_RendererLogicalPresentation presentation =
            SDL_LOGICAL_PRESENTATION_DISABLED;
        test.Expect(SDL_GetRenderOutputSize(renderer, &outputWidth, &outputHeight),
                    "Native renderer reports its runtime output size");
        test.Expect(SDL_GetRenderLogicalPresentation(
                        renderer, &logicalWidth, &logicalHeight, &presentation) &&
                        logicalWidth == 1280 && logicalHeight == 720 &&
                        presentation == SDL_LOGICAL_PRESENTATION_LETTERBOX,
                    "Native renderer uses the fixed logical client layout");

        const auto layout = nativeGraphics.GetSidePanelLayout();
        std::cout << "[RUNTIME] output=" << outputWidth << 'x' << outputHeight
                  << " panel={" << layout.panelBounds.x << ',' << layout.panelBounds.y
                  << ',' << layout.panelBounds.w << ',' << layout.panelBounds.h << "}"
                  << " content={" << layout.contentBounds.x << ',' << layout.contentBounds.y
                  << ',' << layout.contentBounds.w << ',' << layout.contentBounds.h << "}"
                  << std::endl;

        SDL_SetRenderDrawColor(renderer, 5, 7, 9, 255);
        SDL_RenderClear(renderer);
        GraphicsTestAccess::DrawQuestRows(nativeGraphics, syntheticQuests);
        SDL_Surface* syntheticPixels = SDL_RenderReadPixels(renderer, nullptr);
        const Pixel background{5, 7, 9, 255};
        const SDL_FRect insideGlyphRegion{
            syntheticRows[6].titlePosition.x,
            syntheticRows[6].titlePosition.y,
            145.0f,
            9.0f};
        const SDL_FRect belowContentGlyphRegion{
            syntheticRows[6].progressPosition.x,
            syntheticRows[6].progressPosition.y,
            145.0f,
            9.0f};
        test.Expect(syntheticPixels != nullptr &&
                        CountPixelsDifferentFrom(syntheticPixels,
                            insideGlyphRegion, background) > 0,
                    "Overflow fixture row visibly renders its in-bounds title");
        test.Expect(syntheticPixels != nullptr &&
                        belowContentGlyphRegion.y >=
                            layout.contentBounds.y + layout.contentBounds.h &&
                        CountPixelsDifferentFrom(syntheticPixels,
                            belowContentGlyphRegion, background) == 0,
                    "Quest row clipping suppresses glyphs below the content boundary");
        if (syntheticPixels != nullptr) SDL_DestroySurface(syntheticPixels);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDebugText(renderer,
            belowContentGlyphRegion.x,
            belowContentGlyphRegion.y,
            "Logs: 10 / 10");
        SDL_Surface* postClipPixels = SDL_RenderReadPixels(renderer, nullptr);
        test.Expect(postClipPixels != nullptr &&
                        CountPixelsDifferentFrom(postClipPixels,
                            belowContentGlyphRegion, background) > 0,
                    "Quest drawing clears its clip before later UI rendering");
        if (postClipPixels != nullptr) SDL_DestroySurface(postClipPixels);

        Player nativePlayer(101, PlayerInitializationMode::EMPTY);
        SelectTab(nativeGraphics, 1);
        const std::array<std::pair<QuestState, int>, 5> states{{
            {QuestState::AVAILABLE, 0},
            {QuestState::ACTIVE, 0},
            {QuestState::ACTIVE, 6},
            {QuestState::READY_TO_COMPLETE, 10},
            {QuestState::COMPLETED, 10}}};
        for (const auto& [state, progress] : states)
        {
            QuestSystem::TryRestore(nativePlayer.GetQuestJournal(), {{QuestId::GATHERING_BASICS, state, progress}, {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0}, {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0}, {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0}, {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0}, {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}});
            const auto nativeView = nativeGraphics.BuildQuestPanelView(nativePlayer);
            SDL_SetRenderDrawColor(renderer, 5, 7, 9, 255);
            SDL_RenderClear(renderer);
            GraphicsTestAccess::DrawQuest(nativeGraphics, nativePlayer);
            SDL_Surface* pixels = SDL_RenderReadPixels(renderer, nullptr);
            test.Expect(pixels != nullptr,
                        "Native Quest render can be read back for every state");
            if (pixels != nullptr)
            {
                const Pixel outside = ReadPixel(
                    pixels,
                    static_cast<int>(layout.panelBounds.x) - 2,
                    static_cast<int>(layout.panelBounds.y) + 2);
                const Pixel body = ReadPixel(
                    pixels,
                    static_cast<int>(layout.panelBounds.x) + 2,
                    static_cast<int>(layout.panelBounds.y) + 2);
                test.Expect(outside.red == 5 && outside.green == 7 && outside.blue == 9,
                            "Quest render does not paint over the world outside the panel");
                test.Expect(body.red == 24 && body.green == 27 && body.blue == 31,
                            "Quest render draws the standard dark panel body");
                test.Expect(HasYellowText(pixels, nativeView.titlePosition),
                            "Quest title is rendered inside the panel for every state");
                SDL_DestroySurface(pixels);
            }
        }

        SDL_SetRenderDrawColor(renderer, 5, 7, 9, 255);
        SDL_RenderClear(renderer);
        GraphicsTestAccess::DrawSkills(nativeGraphics, nativePlayer);
        SDL_Surface* skillPixels = SDL_RenderReadPixels(renderer, nullptr);
        SDL_SetRenderDrawColor(renderer, 5, 7, 9, 255);
        SDL_RenderClear(renderer);
        GraphicsTestAccess::DrawInventory(nativeGraphics, nativePlayer.GetInventory());
        SDL_Surface* inventoryPixels = SDL_RenderReadPixels(renderer, nullptr);
        test.Expect(skillPixels != nullptr && inventoryPixels != nullptr &&
                        ReadPixel(skillPixels,
                            static_cast<int>(layout.panelBounds.x) + 2,
                            static_cast<int>(layout.panelBounds.y) + 2).red == 24 &&
                        ReadPixel(inventoryPixels,
                            static_cast<int>(layout.panelBounds.x) + 2,
                            static_cast<int>(layout.panelBounds.y) + 2).red == 24,
                    "Skills, Inventory and Quests render the same runtime panel body");
        if (skillPixels != nullptr) SDL_DestroySurface(skillPixels);
        if (inventoryPixels != nullptr) SDL_DestroySurface(inventoryPixels);
        CheckQuestFullRender(test, nativeGraphics);
    }
    else
    {
        test.Expect(false, "Native SDL renderer initializes for Quest rendering regression");
    }

    return test.Finish();
}
