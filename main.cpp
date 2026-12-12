#define SDL_MAIN_USE_CALLBACKS
#include <C:\Users\arczi\main\cpp\Rule poker\vendored\SDL\include\SDL3\SDL.h>
#include <C:\Users\arczi\main\cpp\Rule poker\vendored\SDL\include\SDL3\SDL_main.h>
#include <C:\Users\arczi\main\cpp\Rule poker\vendored\SDL3_mixer\include\SDL3_mixer\SDL_mixer.h>
#include <vector>

static uint64_t tickf = SDL_GetTicksNS();
static uint64_t tickl;
static float fps = 1000000000 / 60;

static const int w = 1390;
static const int h = 740;

static SDL_Window *win = NULL;
static SDL_Renderer *render = NULL;
static std::vector<SDL_Texture*> texture;
static std::vector<SDL_FRect> rect;
static MIX_Mixer *mixer = NULL;
static MIX_Audio *audio = NULL;
static MIX_Track *tracks[2];

static struct {
    bool space = false;
}keys;

std::vector<const char*> path = 
{
"sprites\\background.png",
"sprites\\pokertable.png",
"sprites\\button_start.png",
"sprites\\button_quit.png",
"sprites\\cards\\BACK.png",
"sprites\\cards\\1-C.png",
"sprites\\cards\\1-D.png",
"sprites\\cards\\1-H.png",
"sprites\\cards\\1-P.png",
"sprites\\cards\\2-C.png",
"sprites\\cards\\2-D.png",
"sprites\\cards\\2-H.png",
"sprites\\cards\\2-P.png",
"sprites\\cards\\3-C.png",
"sprites\\cards\\3-D.png",
"sprites\\cards\\3-H.png",
"sprites\\cards\\3-P.png",
"sprites\\cards\\4-C.png",
"sprites\\cards\\4-D.png",
"sprites\\cards\\4-H.png",
"sprites\\cards\\4-P.png",
"sprites\\cards\\5-C.png",
"sprites\\cards\\5-D.png",
"sprites\\cards\\5-H.png",
"sprites\\cards\\5-P.png",
"sprites\\cards\\6-C.png",
"sprites\\cards\\6-D.png",
"sprites\\cards\\6-H.png",
"sprites\\cards\\6-P.png",
"sprites\\cards\\7-C.png",
"sprites\\cards\\7-D.png",
"sprites\\cards\\7-H.png",
"sprites\\cards\\7-P.png",
"sprites\\cards\\8-C.png",
"sprites\\cards\\8-D.png",
"sprites\\cards\\8-H.png",
"sprites\\cards\\8-P.png",
"sprites\\cards\\9-C.png",
"sprites\\cards\\9-D.png",
"sprites\\cards\\9-H.png",
"sprites\\cards\\9-P.png",
"sprites\\cards\\10-C.png",
"sprites\\cards\\10-D.png",
"sprites\\cards\\10-H.png",
"sprites\\cards\\10-P.png",
"sprites\\cards\\A-C.png",
"sprites\\cards\\A-D.png",
"sprites\\cards\\A-H.png",
"sprites\\cards\\A-P.png",
"sprites\\cards\\J-C.png",
"sprites\\cards\\J-D.png",
"sprites\\cards\\J-H.png",
"sprites\\cards\\J-P.png",
"sprites\\cards\\JOKER.png",
"sprites\\cards\\K-C.png",
"sprites\\cards\\K-D.png",
"sprites\\cards\\K-H.png",
"sprites\\cards\\K-P.png",
"sprites\\cards\\Q-C.png",
"sprites\\cards\\Q-D.png",
"sprites\\cards\\Q-H.png",
"sprites\\cards\\Q-P.png"
};

bool init_mixer(MIX_Track **track, const char *path)
{
    char *str = NULL;
    mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if(mixer == NULL)
    {
        return false;
    }
    SDL_asprintf(&str, "%s%s", SDL_GetBasePath(), path);
    audio = MIX_LoadAudio(mixer, str, true);
    if(audio == NULL)
    {
        return false;
    }
    *track = MIX_CreateTrack(mixer);
    if(track == NULL)
    {
        return false;
    }
    MIX_SetTrackAudio(*track, audio);
    return true;
}
bool menu = true;

SDL_FRect mouse;
SDL_FRect buff;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
    char *str = NULL;
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))
    {
        SDL_Log("Error init SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if(!MIX_Init())
    {
        SDL_Log("Error init SDL_mixer: ", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    win = SDL_CreateWindow("main", w, h, 0);
    if(win == NULL)
    {
        SDL_Log("Error creating window: %s", SDL_GetError());
        return SDL_APP_FAILURE; 
    }
    render = SDL_CreateRenderer(win, NULL);
    if(render == NULL)
    {
        SDL_Log("Error creating renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    for(const char * r : path)
    {
        str = NULL;
        SDL_asprintf(&str, "%s%s", SDL_GetBasePath(), r);
        SDL_Texture *t = SDL_LoadTexture(render, str);
        if(t == NULL)
        {
            SDL_Log("Error loading texture: %s", SDL_GetError());
            return SDL_APP_FAILURE;
        }
        texture.push_back(t);
    }
    if(!init_mixer(&tracks[0], "music\\music.wav"))
    {
        SDL_Log("Error loadin track: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    else if(!init_mixer(&tracks[1], "music\\flip_card.wav"))
    {
        SDL_Log("Error loading track: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if(!MIX_PlayTrack(tracks[0], -1))
    {
        SDL_Log("Error playing track: %s", SDL_GetError());
    }
    float wb, hb;
    //poker table
    SDL_GetTextureSize(texture.at(1), &wb, &hb);
    buff.h = hb;
    buff.w = wb;
    buff.x = 50;
    buff.y = 50;
    rect.push_back(buff);
    //play button
    SDL_GetTextureSize(texture.at(2), &wb, &hb);
    buff.h = hb;
    buff.w = wb;
    buff.x = 645;
    buff.y = 400;
    rect.push_back(buff);
    //quit button
    buff.h = hb;
    buff.w = wb;
    buff.x = 645;
    buff.y = 450;
    rect.push_back(buff);
    //card 1 
    buff.w = 60;
    buff.h = 80;
    buff.x = 625;
    buff.y = 540;
    rect.push_back(buff);
    //card 2
    buff.h = 60;
    buff.h = 80;
    buff.x = 705;
    buff.y = 540;
    rect.push_back(buff);
    //background
    int loop = 0;
    for(int x = 0; x < h; x += 16)
    {
        for(int i = 0; i < w; i += 16)
        {
            buff.h = 16;
            buff.w = 16;
            buff.x = i;
            buff.y = x;
            rect.push_back(buff);
            loop++;
        }
    }
    mouse.h = 1;
    mouse.w = 1;
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *ev)
{
    if(ev->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }
    if(ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN)
    {
        if(ev->button.button){
            if(SDL_HasRectIntersectionFloat(&mouse, &rect.at(1)))
            {
                menu = false;
            }
            if(SDL_HasRectIntersectionFloat(&mouse, &rect.at(2)))
            {
                return SDL_APP_SUCCESS;
            }
        }
    }
    if(ev->type == SDL_EVENT_KEY_DOWN)
    {
        if(ev->key.key == SDLK_SPACE){if(keys.space == false){MIX_PlayTrack(tracks[1], 0);}keys.space = true;}
        if(ev->key.key == SDLK_ESCAPE){menu = true;}
    }
    if(ev->type == SDL_EVENT_KEY_UP)
    {
        if(ev->key.key == SDLK_SPACE){if(keys.space == true){MIX_PlayTrack(tracks[1], 0);}keys.space = false;}
    }
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    SDL_SetRenderDrawColor(render, 255, 255, 255, 255);
    SDL_RenderClear(render);
    int loop = 2;
    for(int x = 0; x < h; x += 16)
    {
        for(int i = 0; i < w; i += 16)
        {
            SDL_RenderTexture(render, texture.at(0), NULL, &rect.at(loop));
            loop++;
        }
    }
    SDL_RenderTexture(render, texture.at(1), NULL, &rect.at(0));
    if(menu)
    {
        SDL_GetMouseState(&mouse.x, &mouse.y);
        SDL_RenderTexture(render, texture.at(2), NULL, &rect.at(1));
        SDL_RenderTexture(render, texture.at(3), NULL, &rect.at(2));
    }
    if(!menu)
    {
        if(keys.space == true)
        {
            SDL_RenderTexture(render, texture.at(32), NULL, &rect.at(3));
            SDL_RenderTexture(render, texture.at(7), NULL, &rect.at(4));
        }
        else
        {
            SDL_RenderTexture(render, texture.at(4), NULL, &rect.at(3));
            SDL_RenderTexture(render, texture.at(4), NULL, &rect.at(4));
        }
    }
    SDL_RenderPresent(render);
    tickl = SDL_GetTicksNS();
    if(tickl - tickf < fps)
    {
        SDL_DelayNS(fps - (tickl - tickf));
    }
    tickf = SDL_GetTicksNS();
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    MIX_Quit();
}