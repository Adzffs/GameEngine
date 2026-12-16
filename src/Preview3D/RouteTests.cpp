#include "GameView.h"
#include "Core/Engine.h"
#include "Core/EngineClickRouting.h"
#include "Content/Import/StarterWorldRuntimeInput.h"
#include <iostream>
#include <stdexcept>

using namespace preview;

static void require(bool ok, const char *message)
{
    if (!ok) throw std::runtime_error(std::string(message)+" / "+SDL_GetError());
}

struct GraphicsTestAccess
{
    static const Graphics::WorldContextMenu &context(const Graphics &g) { return g.worldContextMenu; }
};

// Native integration test. Advance the actual server without real-time sleeps.
// No coordinate writes, direct inventory edits or server shortcuts.
struct EngineTestAccess
{
    Engine &engine;
    GameView &view;
    Graphics &g;
    World &world;
    Player &player;
    std::filesystem::path folder;

    static Player &start(Engine &engine)
    {
        require(engine.graphics.Initialize() && engine.InitializeWorldForRun(),"initialize client");
        return *dynamic_cast<Player *>(engine.world.GetEntityByID(engine.playerID));
    }

    EngineTestAccess(Engine &engine,GameView &view,const char *path)
        : engine(engine),view(view),g(engine.graphics),world(engine.world),
          player(start(engine)),folder(path)
    {
        std::filesystem::create_directories(folder);
        require(!engine.playerPersistenceLifecycle,"temporary player only");
    }

    void draw(const char *name=nullptr)
    {
        std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> output(nullptr,SDL_DestroyTexture);
        if (name)
        {
            output.reset(SDL_CreateTexture(g.renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,1280,720));
            require(output && SDL_SetRenderTarget(g.renderer,output.get()),"capture target");
        }
        auto &p = player.GetPosition();
        auto id = player.GetID();
        g.Render(world.GetMap(),world.GetEntities(),world.GetResources(),world.GetStations(),
            world.GetGroundItems(),world.GetMeleeCombatFeedbacks(),p.GetX(),p.GetY(),
            player.GetInventory(),player.GetEquipment(),player,world.GetActionForEntity(id),
            world.GetMeleeTargetEntityID(id).value_or(-1),-1,-1,0,0,-1,-1,
            &world.GetMeleeAttackPresentations(),nullptr);
        if (!name) return;
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(
            SDL_RenderReadPixels(g.renderer,nullptr),SDL_DestroySurface);
        require(image && SDL_SavePNG(image.get(),(folder/name).string().c_str()),"save capture");
        require(SDL_SetRenderTarget(g.renderer,nullptr),"restore display");
        std::cout << name << " tick " << world.GetCurrentTick() << " at "
                  << p.GetX() << "," << p.GetY() << std::endl;
    }

    void push(SDL_Event event)
    {
        require(SDL_PushEvent(&event),"push");
        bool running = true;
        g.ProcessEvents(running,&world);
        require(running,"window closed");
    }
    void key(SDL_Scancode code)
    {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.scancode = code;
        push(e);
    }
    void click(float x,float y,bool right=false)
    {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.button = right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
        require(SDL_RenderCoordinatesToWindow(g.renderer,x,y,&e.button.x,&e.button.y),"pointer conversion");
        push(e);
        if (right) { e.type = SDL_EVENT_MOUSE_BUTTON_UP; push(e); }
    }
    void select(int x,int y,float height,Graphics::WorldHoverTargetType kind,
                float zOffset=0,bool context=false)
    {
        auto uv = view.project(center(x,y)+Vec{0,height,zOffset});
        require(uv && uv->x>0 && uv->x<1 && uv->y>0 && uv->y<1,"target out of shot");
        auto hit = view.Pick(1280*uv->x,720*uv->y);
        require(hit && hit->x==x && hit->y==y && hit->target.type==kind,"wrong target under cursor");
        click(1280*uv->x,720*uv->y,context);
        if (context)
        {
            const auto &menu = GraphicsTestAccess::context(g);
            require(menu.open && menu.target.id==hit->target.id && menu.target.type==kind,"context identity");
            click(menu.bounds.x+12,menu.bounds.y+12);
        }
        int tx,ty,mx,my;
        require(g.ConsumeClickedTile(tx,ty,mx,my) && tx==x && ty==y,"world click missing");
        require(EngineClickRouting::HandleWorldClick(g,world,player.GetID(),tx,ty,mx,my),"invalid click");
    }

    void step()
    {
        engine.Update();
        engine.SynchronizeBankPresentation();
        engine.SynchronizeShopPresentation();
        StationType opened;
        if (world.ConsumeOpenedStation(player.GetID(),opened)) g.OpenStationMenu(opened);
    }
    void until(auto predicate, const char *message)
    {
        for (int i=0;i<100 && !predicate();++i) step();
        require(bool(predicate()),message);
    }
    bool at(int x,int y) const
    {
        return player.GetPosition().GetX()==x && player.GetPosition().GetY()==y;
    }

    void equip(ItemType tool)
    {
        auto layout = g.GetSidePanelLayout();
        click(layout.tabBounds[2].x+10,layout.tabBounds[2].y+10);
        require(g.IsSidePanelOpen(),"bag open");
        draw();
        int slot = 0;
        for (auto &s : player.GetInventory().GetSlots())
        {
            if (s.GetItemType()==tool) break;
            ++slot;
        }
        require(slot<Inventory::SlotCount,"tool in bag");
        click(layout.panelBounds.x+30+44*(slot%7),layout.panelBounds.y+54+44*(slot/7));
        int chosen=-1;
        require(g.ConsumeInventorySlotClick(chosen) && chosen==slot,"select tool");
        world.EnqueueCommand(UseInventoryItemCommand{player.GetID(),chosen});
        step();
        require(player.GetEquipment().IsEquipped(tool),"equipped tool");
        key(SDL_SCANCODE_ESCAPE);
        require(!g.IsSidePanelOpen(),"bag closed");
    }

    void gather(SDL_Scancode location, int x,int y,ItemType tool, ItemType reward,
                SkillType skill,const char *file)
    {
        equip(tool);
        key(location);
        view.Zoom(-6);
        draw();
        const int initial = player.GetInventory().GetItemAmount(reward);
        const auto xp = player.GetSkills().GetSkill(skill).GetXP();
        select(x,y,.22f,Graphics::WorldHoverTargetType::RESOURCE);
        until([&]{return world.GetActionForEntity(player.GetID())!=nullptr;},"gathering action");
        key(SDL_SCANCODE_SPACE);
        draw();
        draw(file);
        until([&]{return player.GetInventory().GetItemAmount(reward)>initial;},"gathering reward");
        require(player.GetSkills().GetSkill(skill).GetXP()>xp,"gathering xp");
    }

    void run()
    {
        using Type = Graphics::WorldHoverTargetType;
        int id = player.GetID();
        draw();
        draw("spawn.png");
        key(SDL_SCANCODE_3);
        draw();
        require(at(5,28),"camera must not move character");
        select(14,25,.86f,Type::FRIENDLY_NPC,0,true);
        until([&]{return world.GetActiveDialogueSession(id);},"Mara did not respond");
        draw("mara.png");
        const auto quest = g.GetDialogueQuestButtonRectangle(0);
        require(quest.w>0,"quest control");
        click(quest.x+4,quest.y+5);
        require(engine.EnqueuePendingDialogueCommand(),"accept quest");
        step();
        const auto *record = player.GetQuestJournal().TryGet(QuestId::GATHERING_BASICS);
        require(record && record->state==QuestState::ACTIVE,"gathering quest active");
        if (world.GetActiveDialogueSession(id))
        {
            key(SDL_SCANCODE_ESCAPE);
            require(engine.EnqueuePendingDialogueCommand(),"dialogue close request");
            step();
        }
        require(!world.GetActiveDialogueSession(id),"close dialogue");

        key(SDL_SCANCODE_1);
        draw();
        select(33,30,0,Type::NONE);
        until([&]{return at(33,30);},"bank road");
        key(SDL_SCANCODE_1);
        draw("bank-road.png");
        select(35,27,.9f,Type::FRIENDLY_NPC);
        until([&]{return g.GetDialoguePresentationState().IsOpen();},"Elia did not respond");
        const auto *talk = g.GetDialoguePresentationState().GetEvent();
        require(talk && talk->npcType==NpcType::ELIA_REED,"wrong villager");
        require(talk->isTerminal && !world.GetActiveDialogueSession(id),"Elia terminal event");
        draw("elia.png");
        key(SDL_SCANCODE_ESCAPE);
        require(!g.GetDialoguePresentationState().IsOpen() &&
                !engine.EnqueuePendingDialogueCommand(),"Elia dismissal stays local");
        step();
        key(SDL_SCANCODE_1);
        key(SDL_SCANCODE_HOME);
        draw();
        select(33,25,0,Type::NONE);
        until([&]{return at(33,25);},"bank doorway");
        key(SDL_SCANCODE_9);
        draw("inside.png");
        select(33,21,.6f,Type::STATION);
        until([&]{return world.GetBankSession(id);},"bank session");
        require(at(33,22) && g.IsStationMenuOpen(),"counter reach");
        draw("bank.png");
        constexpr auto axe = ItemType::BRONZE_AXE;
        int slot = 0;
        for (auto &s : player.GetInventory().GetSlots())
        {
            if (s.GetItemType()==axe) break;
            ++slot;
        }
        require(slot<Inventory::SlotCount,"axe in fresh inventory");
        click(710+46*(slot%7),218+50*(slot/7));
        key(SDL_SCANCODE_ESCAPE);
        require(g.IsStationMenuOpen(),"rapid Escape lost deposit");
        require(engine.EnqueuePendingBankCommand() && !engine.EnqueuePendingBankCommand(),"single deposit");
        require(player.GetBank().GetItemAmount(axe)==0,"predicted deposit");
        step();
        require(player.GetBank().GetItemAmount(axe)==1 && !player.GetInventory().GetItemAmount(axe),"deposit");
        SDL_Event e{};
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.text = "h";
        push(e);
        click(262,218);
        require(!engine.EnqueuePendingBankCommand(),"hidden withdrawal");
        key(SDL_SCANCODE_BACKSPACE);
        e.text.text = "axe";
        push(e);
        draw("deposit.png");
        click(262,218);
        require(engine.EnqueuePendingBankCommand(),"withdraw command");
        step();
        require(player.GetInventory().GetItemAmount(axe)==1 && !player.GetBank().GetItemAmount(axe),"withdraw");
        key(SDL_SCANCODE_ESCAPE);
        require(engine.EnqueuePendingBankCommand(),"bank close");
        step();
        require(!world.GetBankSession(id),"bank still open");
        key(SDL_SCANCODE_1);
        draw();
        select(33,29,0,Type::NONE);
        until([&]{return at(33,29);},"exit bank");
        draw("return.png");
        key(SDL_SCANCODE_9);
        draw();
        select(33,21,1.3f,Type::STATION,-.53f);
        until([&]{return world.GetBankSession(id);},"bank teller on revisit");
        require(at(33,22) && !player.GetBank().GetItemAmount(axe) &&
                player.GetInventory().GetItemAmount(axe)==1,"balance on revisit");
        key(SDL_SCANCODE_ESCAPE);
        require(engine.EnqueuePendingBankCommand(),"teller close");
        step();
        std::cout << "PASS: context, Elia, rapid Escape and teller revisit" << std::endl;
        gather(SDL_SCANCODE_7,28,55,axe,ItemType::LOG,SkillType::WOODCUTTING,"wood.png");
        require(record->progress>0,"quest counts committed woodcutting");
        gather(SDL_SCANCODE_5,88,58,ItemType::BRONZE_PICKAXE,ItemType::COPPER_ORE,
               SkillType::MINING,"mine.png");
        key(SDL_SCANCODE_4);
        draw();
        select(67,49,.55f,Type::STATION);
        until([&]{return g.IsStationMenuOpen();},"workshop");
        require(g.GetOpenStationType()==StationType::FURNACE,"furnace panel");
        draw("workshop.png");
        key(SDL_SCANCODE_ESCAPE);
        require(g.ConsumeStationMenuClose(),"close workshop");
        world.EnqueueCommand(CloseStationCommand{id});
        step();
        key(SDL_SCANCODE_8);
        draw();
        select(84,82,.53f,Type::MONSTER);
        until([&]{return !world.GetMeleeCombatEvents().empty();},"live combat");
        draw("combat.png");
        std::cout << "PASS: quest, equip, woodcutting, mining, XP, furnace and combat" << std::endl;
        std::cout << "PASS: spawn, Mara, bank door, counter, deposit, filter, withdraw, leave\n";
    }
};

int main(int argc,char **argv)
try
{
    require(argc==3,"usage: Embervale3DRouteTests district.json output-directory");
    SDL_SetHint(SDL_HINT_GPU_DRIVER,"direct3d12");
    EngineConfiguration config;
    config.starterWorldSnapshot = StarterWorldImport::LoadFile(argv[1]);
    config.newPlayerMode = PlayerInitializationMode::FRESH_START;
    Engine game(config);
    auto view = std::make_unique<GameView>(*config.starterWorldSnapshot);
    auto *raw = view.get();
    game.SetWorldView(std::move(view));
    EngineTestAccess(game,*raw,argv[2]).run();
    return 0;
}
catch (const std::exception &e)
{
    std::cerr << "FAIL: " << e.what() << std::endl;
    return 1;
}
