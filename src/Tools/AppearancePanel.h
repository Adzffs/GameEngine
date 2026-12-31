#pragma once
#include "CharacterFitPreview.h"

class AppearancePanel
{
public:
    explicit AppearancePanel(const std::optional<std::filesystem::path> &save) : profile(save) {}
    bool IsOpen() const { return draft.has_value() && !suspended; }
    const AppearanceProfile &Profile() const { return profile; }
    void Open(const CharacterFitPreview &actor);
    void Cancel() { draft.reset(); suspended = false; }
    void Suspend() { if (draft) suspended = true; }
    void Input(const SDL_Event &event, CharacterFitPreview &actor);
    void Draw(SDL_Renderer *renderer, Uint64 tick, float mouseX, float mouseY,
        ItemType equipped, ItemType shield);

private:
    void Change(int delta);
    void Apply(CharacterFitPreview &actor);
    AppearanceProfile profile;
    std::optional<CharacterFitPreview> draft;
    CharacterAppearance baseline;
    bool suspended = false;
    int field = 0, direction = 0, animation = 0;
    Uint64 previous = 0;
    const char *error = nullptr;
};
