#include "RiverCrossingLauncher.h"
#include "RiverCrossingScene.h"
#include "../Content/Import/StarterWorldRuntimeInput.h"
#include "../Graphics/Graphics.h"
#include "../Persistence/PlayerSaveSlot.h"
#include "../World/World.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <ctime>
#include <optional>
#include <stdexcept>

namespace
{
    namespace fs = std::filesystem;
    using Choice = RiverCrossingLauncher::Choice;
    constexpr Uint32 Gold=0xf0c887, Cream=0xfff1cf, Mint=0x97dfc3, Dim=0xa5bbc0;
    constexpr std::array<const char *,3> Files{
        "river-crossing.save","river-crossing-2.save","river-crossing-3.save"};
    constexpr std::array<const char *,5> Suffix{
        ".recovered.save",".bak",".tmp",".bak.retained",".tmp.retained"};
    constexpr std::array<const char *,5> Labels{
        "Recovered slot","Backup","Interrupted","Older backup","Older write"};
    constexpr SDL_FRect Tab(int i) { return {695.f+i*167,156,155,52}; }
    constexpr SDL_FRect Row(int i) { return {695,237.f+i*51,489,43}; }
    constexpr SDL_FRect Primary{695,376,489,66}, Temporary{695,458,489,60};
    constexpr SDL_FRect Recover{695,534,489,60}, Back{695,540,489,49};

    bool Inside(float x,float y,SDL_FRect b)
    {
        return x>=b.x && y>=b.y && x<b.x+b.w && y<b.y+b.h;
    }

    struct Screen
    {
        SDL_Renderer *r;
        void Colour(Uint32 c,Uint8 a=255) const
        {
            SDL_SetRenderDrawColor(r,Uint8(c>>16),Uint8(c>>8),Uint8(c),a);
        }
        void Fill(SDL_FRect b,Uint32 c,Uint8 a=255) const
        {
            Colour(c,a); SDL_RenderFillRect(r,&b);
        }
        void Edge(SDL_FRect b,Uint32 c) const
        {
            Colour(c); SDL_RenderRect(r,&b);
        }
        void Text(float x,float y,const std::string &s,Uint32 colour,float scale=1.5f) const
        {
            Colour(colour);
            SDL_SetRenderScale(r,scale,scale);
            SDL_RenderDebugText(r,x/scale,y/scale,s.c_str());
            SDL_SetRenderScale(r,1,1);
        }
        void Centre(SDL_FRect b,const std::string &s,Uint32 colour,float scale=2) const
        {
            Text(std::round(b.x+b.w/2-s.size()*4*scale),std::round(b.y+b.h/2-4*scale),s,colour,scale);
        }
        void Title() const
        {
            // Hand-lettered seven-column capitals, with the two end letters raised.
            static constexpr int glyphs[][9]{
                {127,49,48,50,62,50,48,49,127}, {99,119,127,107,107,99,99,99,99},
                {126,51,51,50,62,51,51,51,126}, {127,49,48,50,62,50,48,49,127},
                {126,51,51,51,62,54,51,51,115}, {99,99,99,54,54,54,28,28,8},
                {8,28,54,54,99,127,99,99,99}, {120,48,48,48,48,48,49,51,127},
                {127,49,48,50,62,50,48,49,127}
            };
            for(int pass=0;pass<3;++pass) for(int n=0;n<9;++n)
                for(int row=0;row<9;++row) for(int x=0;x<7;++x)
                    if(glyphs[n][row] & (64>>x))
                    {
                        const float size=(n==0 || n==8) ? 8.f : 7.f;
                        const float left=70.f+58*n+x*size;
                        const float top=151.f-(9-row)*size;
                        if(!pass) Fill({left-3,top-2,size+6,size+11},0x241e30);
                        else Fill({left,top+(pass==1?5:0),size,size},
                            pass==1 ? 0x8e4934 : row<3 ? 0xffedbb : row<7 ? 0xffcf7d : 0xefab5f);
                    }
            Fill({125,57,179,2},Gold); Fill({354,57,179,2},Gold);
            for(int y=-3;y<=3;++y)
            {
                float w=(4-std::abs(y))*3.f;
                Fill({329-w,57+3.f*y,2*w,3},Gold);
            }
            Centre({55,169,550,36},"R I V E R   C R O S S I N G",Cream,1.5f);
        }
    };

    std::string Coordinates(const PlayerSaveFileLoadResult &file)
    {
        const auto &s=*file.GetSaveData();
        return std::to_string(s.positionX)+", "+std::to_string(s.positionY);
    }

    std::string Modified(fs::path path, const PlayerSaveFileLoadResult &file)
    {
        if (!file.IsSuccess()) return {};
        if (file.FromBackup()) path += ".bak";
        std::error_code error;
        const auto changed = fs::last_write_time(path, error);
        if (error) return {};
        const auto time = std::chrono::system_clock::to_time_t(
            std::chrono::file_clock::to_sys(changed));
        char label[32]{};
        if (const auto *utc = std::gmtime(&time))
            std::strftime(label, sizeof label, "%Y-%m-%d %H:%M UTC", utc);
        return label;
    }

    class Menu
    {
    public:
        Menu(SDL_Renderer *renderer,const fs::path &root,bool showRecovery,const std::string &error,
             const fs::path &retrySlot)
            : screen{renderer}, scene(renderer), base(root),
              snapshot(StarterWorldImport::LoadFile(base/"content/worlds/river-crossing.blockout.json")),
              recovery(showRecovery),
              message(error.substr(0,error.find('\n')))
        {
            const auto *folder=SDL_GetBasePath();
            if(!folder) throw std::runtime_error(SDL_GetError());
            CharacterFitPreview actor(renderer,fs::path{reinterpret_cast<const char8_t *>(folder)} /
                "assets/embervale/custom-character-pilot",false,false,true);
            preview.emplace(actor,2.6f);
            for (int i=0; i<3; ++i)
            {
                if (retrySlot.filename()==Files[i]) index=i;
                if (retrySlot.filename()==std::string(Files[i])+Suffix[0])
                {
                    index=i;
                    recovery=true;
                }
            }
            Refresh();
        }

        // A decoded save must also reconstruct in River Crossing. Preview in
        // isolation and leave backup promotion to the locked gameplay load.
        std::string Check(PlayerSaveFileLoadResult &file) const
        {
            if (!file.IsSuccess()) return {};
            World staging(snapshot);
            const auto restored=staging.StagePlayerCopy(file);
            if (!restored.IsSuccess())
            {
                file.SetFailure();
                return {};
            }
            return restored.UsedSpawnFallback() ? "spawn" : Coordinates(file);
        }

        void Refresh()
        {
            slot=base/"saves"/Files[index];
            primary=PlayerSaveFileStore::Select(slot);
            location=Check(primary);
            modified=Modified(slot,primary);
            for(size_t i=0;i<copies.size();++i)
            {
                auto candidate=slot;
                candidate+=Suffix[i];
                copies[i]=i==0 ? PlayerSaveFileStore::Select(candidate) : PlayerSaveFileStore::Inspect(candidate);
                locations[i]=Check(copies[i]);
                dates[i]=Modified(candidate,copies[i]);
            }
            focus=0;
            if(recovery)
            {
                while(focus<5 && !Enabled(focus)) ++focus;
            }
            else if(!primary.IsSuccess() && !primary.IsNotFound()) focus=2;
            Dress();
        }
        void Dress()
        {
            auto profile=slot;
            if(recovery && focus==0) profile+=Suffix[0];
            const AppearanceProfile appearance(profile);
            preview->Dress(appearance.Current());
            unreadable=appearance.ReadOnly();
        }
        bool Enabled(int i) const
        {
            if(!recovery) return i!=0 || primary.IsSuccess() || primary.IsNotFound();
            return i==5 || (copies[i].IsSuccess() && (i==0 || copies[0].IsNotFound()));
        }
        void Select(int i)
        {
            if(i<0 || !Enabled(i)) return;
            if(focus!=i) { focus=i; Dress(); }
        }
        void ChangeSlot(int i)
        {
            index=(i+3)%3;
            message.clear();
            Refresh();
        }
        void OpenRecovery(bool open)
        {
            recovery=open;
            message.clear();
            Refresh();
        }
        static Choice Continue(const fs::path &path,const PlayerSaveFileLoadResult &file)
        {
            Choice choice{false,path,{}};
            if(file.IsSuccess()) choice.revision.bytes=file.SourceBytes();
            return choice;
        }
        std::optional<Choice> Activate()
        {
            if(!Enabled(focus)) return {};
            if(!recovery)
            {
                if(focus==0) return Continue(slot,primary);
                if(focus==1) return Choice{false,{},{}};
                OpenRecovery(true);
                return {};
            }
            if(focus==5) { OpenRecovery(false); return {}; }
            auto destination=slot;
            destination+=Suffix[0];
            if(focus==0) return Continue(destination,copies[0]);
            auto candidate=slot;
            candidate+=Suffix[focus];
            World staging(snapshot);
            const bool copied=PlayerSaveSlot::RecoverCopy(staging,candidate,destination,true,message,
                &copies[focus].SourceBytes());
            if(copied)
                message=message.find("could not")!=std::string::npos ?
                    "Copy ready. Look unavailable. Choose Recovered slot." :
                    "Copy verified. Choose Recovered slot to play.";
            else if(message.size()>60) message="Copy failed. Check the files, free space and other sessions.";
            Refresh();
            return {};
        }

        std::optional<Choice> Event(const SDL_Event &event)
        {
            if(event.type==SDL_EVENT_QUIT) return Choice{};
            if(event.type==SDL_EVENT_KEY_DOWN && !event.key.repeat)
            {
                switch(event.key.scancode)
                {
                case SDL_SCANCODE_ESCAPE:
                    if(!recovery) return Choice{};
                    OpenRecovery(false); break;
                case SDL_SCANCODE_1: case SDL_SCANCODE_2: case SDL_SCANCODE_3:
                    ChangeSlot(event.key.scancode-SDL_SCANCODE_1); break;
                case SDL_SCANCODE_LEFT: ChangeSlot(index-1); break;
                case SDL_SCANCODE_RIGHT: ChangeSlot(index+1); break;
                case SDL_SCANCODE_R: OpenRecovery(!recovery); break;
                case SDL_SCANCODE_F5: message.clear(); Refresh(); break;
                case SDL_SCANCODE_UP: case SDL_SCANCODE_DOWN: case SDL_SCANCODE_TAB:
                {
                    const int count=recovery?6:3;
                    const int direction=event.key.scancode==SDL_SCANCODE_UP ? -1 : 1;
                    int next=focus;
                    do { next=(next+direction+count)%count; } while(!Enabled(next));
                    Select(next); break;
                }
                case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE:
                    return Activate();
                default: break;
                }
            }
            const bool click=event.type==SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button==SDL_BUTTON_LEFT;
            if(click || event.type==SDL_EVENT_MOUSE_MOTION)
            {
                const float x=click?event.button.x:event.motion.x, y=click?event.button.y:event.motion.y;
                for(int i=0;i<3;++i) if(Inside(x,y,Tab(i)))
                {
                    if(click) ChangeSlot(i);
                    return {};
                }
                for(int i=0;i<(recovery?6:3);++i)
                {
                    auto b=recovery ? (i==5?Back:Row(i)) : (i==0?Primary:i==1?Temporary:Recover);
                    if(Inside(x,y,b) && Enabled(i))
                    {
                        Select(i);
                        if(click) return Activate();
                    }
                }
            }
            return {};
        }

        void Button(SDL_FRect b,int i,const std::string &label,bool major=false) const
        {
            const bool enabled=Enabled(i), selected=enabled && focus==i;
            screen.Fill(b,!enabled?0x16242b:major?(selected?0x337862:0x285747):selected?0x354951:0x203139);
            screen.Edge(b,selected?Gold:enabled?0x4a686a:0x344249);
            if(selected) screen.Fill({b.x+3,b.y+3,4,b.h-6},Gold);
            screen.Centre(b,label,selected?Cream:enabled?0xdce6df:0x829697,2);
        }
        void Draw(Uint64 now)
        {
            SDL_Renderer *r=screen.r;
            scene.Draw(r,now);
            screen.Title();
            screen.Fill({181,547,98,10},0x081b23,158);
            preview->Draw(231,552,{5,ItemType::NONE,ItemType::NONE},0,now);
            screen.Centre({24,645,600,32},recovery?"R E C O V E R Y":"A   L O C A L   A D V E N T U R E",Mint,1.25f);
            screen.Fill({659,59,577,620},0x060e16,160);
            screen.Fill({651,51,577,620},0x101e26,250);
            screen.Edge({651,51,577,620},0xbc9759);
            screen.Edge({657,57,565,608},0x41403a);
            for(float x : {651.f,1218.f}) for(float y : {51.f,661.f}) screen.Fill({x,y,10,10},Gold);
            screen.Text(695,91,recovery?"Recover a character":"Choose a character",Cream,2.5f);
            screen.Text(696,126,recovery?"Choose a source. Originals stay safe.":"River Crossing  /  Local saves",Mint);
            for(int i=0;i<3;++i)
            {
                const auto box=Tab(i);
                screen.Fill(box,i==index?0x493b2e:0x1b2c34);
                screen.Edge(box,i==index?Gold:0x405256);
                screen.Centre(box,"Slot 0"+std::to_string(i+1),i==index?Gold:Dim,1.75f);
            }
            if(!recovery)
            {
                const bool saved=primary.IsSuccess(), empty=primary.IsNotFound();
                screen.Text(697,240,saved?(primary.FromBackup()?"Backup available":"Saved character"):
                    empty?"Empty slot":"Needs recovery",saved?Mint:Gold,2);
                screen.Text(697,276,slot.filename().string(),Dim);
                std::string caption=empty?"Fresh start with your gathering tools.":"Check recovery or try another slot.";
                if(saved)
                {
                    const auto &s=*primary.GetSaveData();
                    caption="Position "+location+"   HP "+std::to_string(s.currentHealth)+"   "+
                        (s.tutorialStep==TutorialStep::COMPLETE ? "Free play" :
                         "Step "+std::to_string(static_cast<int>(s.tutorialStep)+1)+"/10");
                }
                screen.Text(697,306,caption,Cream,1.5f);
                if(unreadable) screen.Text(697,337,"Look unreadable. Existing file protected.",Gold,1.35f);
                else if(!copies[0].IsNotFound()) screen.Text(697,337,"A separate slot exists under Recover.",Mint,1.35f);
                else if(!modified.empty()) screen.Text(697,337,"Modified "+modified,Dim,1.25f);
                Button(Primary,0,empty?"New character":!saved?"Unavailable":primary.FromBackup()?"Restore and continue":"Continue",true);
                Button(Temporary,1,"Try without saving");
                Button(Recover,2,"Recover");
            }
            else
            {
                for(int i=0;i<5;++i)
                {
                    auto b=Row(i);
                    const auto &copy=copies[i];
                    screen.Fill(b,i==focus?0x295645:0x1b2d36);
                    screen.Edge(b,i==focus?Gold:0x344b52);
                    screen.Text(b.x+13,b.y+(dates[i].empty()?15:7),Labels[i],Enabled(i)?Cream:Dim,1.5f);
                    if(!dates[i].empty()) screen.Text(b.x+13,b.y+25,dates[i],Dim,1.1f);
                    std::string status=copy.IsNotFound()?"Absent":!copy.IsSuccess()?"Unreadable":
                        (i==0?"Play  ":Enabled(i)?"Copy  ":"Kept  ")+locations[i];
                    screen.Text(b.x+290,b.y+15,status,Enabled(i)?Mint:Dim,1.4f);
                }
                screen.Text(696,506,!copies[0].IsNotFound()?"Copy slot reserved. Existing files are protected.":
                    "Select a valid file to create a separate copy.",Gold,1.2f);
                Button(Back,5,"Back");
            }
            if(!message.empty())
            {
                const auto end=message.size()<=65 ? message.size() : message.rfind(' ',65);
                screen.Centre({664,595,550,16},message.substr(0,end),Gold,1);
                if(end<message.size()) screen.Centre({664,607,550,16},message.substr(end+1,65),Gold,1);
            }
            screen.Centre({660,625,558,23},"1-3 Slots   Up/Down Choose   Enter Select   F5 Refresh   Esc Back",Dim,1);
        }
    private:
        Screen screen;
        RiverCrossingScene scene;
        fs::path base,slot;
        StarterWorldExport::Snapshot snapshot;
        std::string location,modified;
        std::array<std::string,5> locations,dates;
        bool recovery=false,unreadable=false;
        std::string message;
        std::optional<CharacterFitPreview> preview;
        PlayerSaveFileLoadResult primary;
        std::array<PlayerSaveFileLoadResult,5> copies;
        int index=0,focus=0;
    };
}

RiverCrossingLauncher::Choice RiverCrossingLauncher::Choose(
    Graphics &graphics,const fs::path &root,bool recovery,const std::string &error,
    const fs::path &retrySlot)
{
    auto *r=graphics.renderer;
    SDL_SetWindowTitle(graphics.window,"Embervale | River Crossing");
    SDL_BlendMode old;
    SDL_GetRenderDrawBlendMode(r,&old);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    Menu menu(r,root,recovery,error,retrySlot);
    for(;;)
    {
        menu.Draw(SDL_GetTicks());
        SDL_RenderPresent(r);
        SDL_Event event;
        if(!SDL_WaitEventTimeout(&event,33)) continue;
        do
        {
            if(event.type==SDL_EVENT_MOUSE_MOTION || event.type==SDL_EVENT_MOUSE_BUTTON_DOWN)
                SDL_ConvertEventToRenderCoordinates(r,&event);
            if(auto result=menu.Event(event))
            {
                SDL_SetRenderDrawBlendMode(r,old);
                return *result;
            }
        } while(SDL_PollEvent(&event));
    }
}
