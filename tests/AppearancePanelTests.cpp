#include "TestSupport.h"
#include "Graphics/Graphics.h"
#include <chrono>
#include <filesystem>
#include <fstream>

struct GraphicsTestAccess
{
    static bool Open(Graphics &g) { return g.appearancePanel && g.appearancePanel->IsOpen(); }
    static CharacterAppearance Live(Graphics &g) { return g.characterFit->Appearance(); }
    static bool Capture(Graphics &g, const char *path)
    {
        auto *r = g.renderer;
        SDL_SetRenderDrawColor(r,55,79,64,255);
        SDL_RenderClear(r);
        g.appearancePanel->Draw(r,1000,0,0,ItemType::NONE,ItemType::NONE);
        auto *pixels = SDL_RenderReadPixels(r,nullptr);
        if (!pixels) return false;
        const bool saved = !path || SDL_SavePNG(pixels,path);
        SDL_DestroySurface(pixels);
        return saved;
    }
};

int main(int argc,char **argv)
{
    namespace fs = std::filesystem;
    using Access = GraphicsTestAccess;
    TestContext test;
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER,"software");
    Graphics g;
    if (!g.Initialize()) return 1;
    const auto root = fs::temp_directory_path() /
        ("embervale-panel-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) return 2;
    const auto save = root / "hero.save";
    bool running = true;
    auto key = [&](SDL_Scancode code) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN; event.key.scancode = code;
        test.Expect(SDL_PushEvent(&event),"Queue key");
        g.ProcessEvents(running);
    };
    auto click = [&](float x,float y) {
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.button = SDL_BUTTON_LEFT; event.button.x = x; event.button.y = y;
        test.Expect(SDL_PushEvent(&event),"Queue mouse input");
        g.ProcessEvents(running);
    };
    g.EnableCharacterPlaytest(save,true);
    if (!Access::Open(g)) { test.Expect(false,"Fresh character opens editor"); return test.Finish(); }
    const auto original = Access::Live(g);
    key(SDL_SCANCODE_LEFT);
    key(SDL_SCANCODE_DOWN);
    key(SDL_SCANCODE_RIGHT);
    key(SDL_SCANCODE_SPACE);
    key(SDL_SCANCODE_Q);
    click(42,650);
    key(SDL_SCANCODE_R);
    int x=0, y=0;
    test.Expect(!g.ConsumeWalkTile(x,y) && !g.ConsumeClickedTile(x,y) && !g.ConsumeRunToggle(),
        "Appearance owns movement and outside clicks");
    test.Expect(Access::Live(g) == original && !fs::exists(root/"hero.save.look"),"Draft stays private");
    key(SDL_SCANCODE_ESCAPE);
    test.Expect(!Access::Open(g) && Access::Live(g)==original && fs::is_empty(root),"Escape discards draft");
    key(SDL_SCANCODE_F4);
    click(1012,228);
    click(1012,228);
    click(1012,290);
    click(1012,290);
    click(1012,349);
    click(1012,410);
    click(1012,475);
    test.Expect(Access::Open(g) && Access::Capture(g,argc>1?argv[1]:nullptr),"Paint all controls on the real renderer");
    for (int facing=0; facing<8; ++facing)
    {
        key(SDL_SCANCODE_E);
        for (int i=0; i<5; ++i)
        {
            key(SDL_SCANCODE_SPACE);
            test.Expect(Access::Open(g) && Access::Capture(g,nullptr),"Paint all action previews");
        }
    }
    const CharacterAppearance chosen{{0,2,2,1,1,1}};
    fs::create_directory(root/"hero.save.look.pending");
    click(930,548);
    test.Expect(Access::Open(g) && Access::Live(g)==original,"Failed Apply leaves previous outfit and retry available");
    fs::remove(root/"hero.save.look.pending");
    key(SDL_SCANCODE_RETURN);
    test.Expect(!Access::Open(g) && Access::Live(g)==chosen && AppearanceProfile(save).Current()==chosen,
        "Retry commits exactly the mouse-selected appearance");
    std::ofstream(save) << "existing player";
    g.EnableCharacterPlaytest(save,true);
    test.Expect(!Access::Open(g) && Access::Live(g)==chosen,"Reload opens on the same outfit");
    key(SDL_SCANCODE_F7);
    test.Expect(Access::Live(g)==chosen,"Temporary shortcut cannot change persistent outfit");
    key(SDL_SCANCODE_F4);
    click(630,548); click(770,548);
    test.Expect(!Access::Open(g) && Access::Live(g)==chosen,"Cancel discards reset");
    key(SDL_SCANCODE_F4);
    key(SDL_SCANCODE_HOME); click(920,550);
    test.Expect(Access::Live(g)==original && AppearanceProfile(save).Current()==original,"Mouse applies reset");
    // Clicking a value, swatch or row padding selects the field only.
    key(SDL_SCANCODE_F4);
    click(810,177); // Skin swatch.
    click(900,230); // Hair value.
    key(SDL_SCANCODE_RETURN);
    test.Expect(Access::Live(g)==original && AppearanceProfile(save).Current()==original,
        "Non-arrow clicks do not change or save a different appearance");
    key(SDL_SCANCODE_F4);
    click(1012,212); // Above the right arrow in the Hair row.
    click(1040,230); // Outside the right edge of the right arrow.
    key(SDL_SCANCODE_RIGHT);
    key(SDL_SCANCODE_RETURN);
    auto focused = original;
    focused.ids[1] = (focused.ids[1]+1)%CharacterAppearance::Sizes[1];
    test.Expect(Access::Live(g)==focused && AppearanceProfile(save).Current()==focused,
        "Row padding focuses Hair without changing it; keyboard Right advances once");
    key(SDL_SCANCODE_F4);
    key(SDL_SCANCODE_HOME);
    key(SDL_SCANCODE_RETURN);
    g.OpenStationMenu(StationType::BANK);
    key(SDL_SCANCODE_F4);
    test.Expect(!Access::Open(g) && g.IsStationMenuOpen(),"Bank retains priority");
    key(SDL_SCANCODE_ESCAPE);
    key(SDL_SCANCODE_F4);
    key(SDL_SCANCODE_RIGHT);
    g.OpenStationMenu(StationType::BANK);
    key(SDL_SCANCODE_F4);
    test.Expect(!Access::Open(g) && Access::Live(g)==original, "Bank suspends private draft");
    key(SDL_SCANCODE_ESCAPE);
    key(SDL_SCANCODE_F4);
    test.Expect(Access::Open(g), "Explicit reopen resumes draft");
    key(SDL_SCANCODE_RETURN);
    test.Expect(Access::Live(g).ids[0]==1, "Resumed draft applies retained selection");
    key(SDL_SCANCODE_F4);
    key(SDL_SCANCODE_HOME);
    key(SDL_SCANCODE_RETURN);
    g.EnableCharacterPlaytest();
    key(SDL_SCANCODE_F7);
    test.Expect(Access::Live(g).ids[CharacterAppearance::Length]==1,"Legacy F7 preserved");
    key(SDL_SCANCODE_F4);
    key(SDL_SCANCODE_RIGHT);
    key(SDL_SCANCODE_RETURN);
    test.Expect(Access::Live(g).ids[0]==1 && AppearanceProfile(save).Current()==original,
        "Temporary apply never touches persistent profile");
    fs::remove(root/"hero.save.look");
    fs::remove(save);
    fs::remove(root);
    return test.Finish();
}
