#include <iostream>
#include <string>
#include <cstdint>
#include <algorithm>
#include <filesystem>
#include <vector>
#include <fstream>
#include <unistd.h>
#include <strings.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

// Constants for window dimensions
#define WIDTH 800
#define HEIGHT 600
// Every process we are going to display with it's name pid state memory in KB (changed to MB)for the output
typedef struct ProcessEntry
{
    int pid;
    std::string name;
    std::string state;
    int ppid;
    long memory_kb;
} ProcessEntry;

// This struct holds all the SDL_Textures and their positions for a single process entry in the UI
typedef struct GProcess
{
    SDL_Texture *icon;
    SDL_Texture *pid_tex;
    SDL_Texture *name_tex;
    SDL_Texture *ppid_tex;
    SDL_Texture *state_tex;
    SDL_Texture *mem_tex;

    SDL_Rect icon_pos;
    SDL_Rect pid_pos;
    SDL_Rect name_pos;
    SDL_Rect ppid_pos;
    SDL_Rect state_pos;
    SDL_Rect mem_pos;
} GProcess;
// This struct holds all the application data, including the font, icons, process entries, sorting state, and header rectangles
typedef struct AppData
{
    TTF_Font *font;

    SDL_Texture *icon_default;
    SDL_Texture *icon_system;
    SDL_Texture *icon_network;

    std::vector<ProcessEntry *> entries;
    std::vector<GProcess *> graphic_entries;

    int sort_column = 0; // 0=PID, 1=NAME, 2=PPID, 3=STATE, 4=MEM
    bool sort_asc = true;
    int scroll_offset = 0;

    SDL_Rect header_pid;
    SDL_Rect header_name;
    SDL_Rect header_ppid;
    SDL_Rect header_state; // NEW: State Header
    SDL_Rect header_mem;
} AppData;

void initialize(SDL_Renderer *renderer, AppData *data_ptr);
void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *data_ptr);
void render(SDL_Renderer *renderer, AppData *data_ptr);
void populateProcesses(SDL_Renderer *renderer, AppData *data_ptr);
void listProcesses(std::vector<ProcessEntry *> &entries);
void clearGProcesses(std::vector<GProcess *> &graphic_entries);
void sortData(AppData *data_ptr);
bool pointInRect(int x, int y, SDL_Rect &rect);
void quit(AppData *data_ptr);
bool cmpPID(const ProcessEntry *a, const ProcessEntry *b);
bool cmpPIDDesc(const ProcessEntry *a, const ProcessEntry *b);
bool cmpName(const ProcessEntry *a, const ProcessEntry *b);
bool cmpNameDesc(const ProcessEntry *a, const ProcessEntry *b);
bool cmpPPID(const ProcessEntry *a, const ProcessEntry *b);
bool cmpPPIDDesc(const ProcessEntry *a, const ProcessEntry *b);
bool cmpState(const ProcessEntry *a, const ProcessEntry *b);
bool cmpStateDesc(const ProcessEntry *a, const ProcessEntry *b);
bool cmpMem(const ProcessEntry *a, const ProcessEntry *b);
bool cmpMemDesc(const ProcessEntry *a, const ProcessEntry *b);

int main(int argc, char *argv[])
{
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();

    SDL_Renderer *renderer;
    SDL_Window *window;
    SDL_CreateWindowAndRenderer(WIDTH, HEIGHT, 0, &window, &renderer);
    SDL_SetWindowTitle(window, "Task Manager");

    AppData data;
    initialize(renderer, &data);

    SDL_Event event;
    Uint32 last_update = SDL_GetTicks();
    bool running = true;

    do
    {
        if (SDL_GetTicks() - last_update > 500)
        {
            clearGProcesses(data.graphic_entries);
            populateProcesses(renderer, &data);
            last_update = SDL_GetTicks();
        }

        render(renderer, &data);

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                running = false;
            }
            handleEvent(&event, renderer, &data);
        }
        SDL_Delay(16);
    } while (running);

    quit(&data);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();

    return 0;
}

void initialize(SDL_Renderer *renderer, AppData *data_ptr)
{
    data_ptr->font = TTF_OpenFont("resources/OpenSans-Regular.ttf", 18);

    SDL_Surface *surf_def = IMG_Load("Images/task.png");
    data_ptr->icon_default = SDL_CreateTextureFromSurface(renderer, surf_def);
    SDL_FreeSurface(surf_def);

    SDL_Surface *surf_sys = IMG_Load("Images/operating-system.png");
    data_ptr->icon_system = SDL_CreateTextureFromSurface(renderer, surf_sys);
    SDL_FreeSurface(surf_sys);

    SDL_Surface *surf_net = IMG_Load("Images/network.png");
    data_ptr->icon_network = SDL_CreateTextureFromSurface(renderer, surf_net);
    SDL_FreeSurface(surf_net);

    // Adjusted headers to properly align all 5 columns
    data_ptr->header_pid = {40, 10, 60, 30};
    data_ptr->header_name = {120, 10, 200, 30};
    data_ptr->header_ppid = {340, 10, 70, 30};
    data_ptr->header_state = {430, 10, 60, 30};
    data_ptr->header_mem = {510, 10, 150, 30};

    populateProcesses(renderer, data_ptr);
}

void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *data_ptr)
{

    if (event->type == SDL_MOUSEBUTTONDOWN && event->button.button == SDL_BUTTON_LEFT)
    {
        int x = event->button.x;
        int y = event->button.y;

        if (pointInRect(x, y, app_state->header_pid))
        {
            if (app_state->selected_column == 0)
            {
                app_state->is_ascending = !app_state->is_ascending;
            }
            else
            {
                app_state->selected_column = 0;
                app_state->is_ascending = true;
            }
        }
        else if (pointInRect(x, y, app_state->header_name))
        {
            if (app_state->selected_column == 1)
            {
                app_state->is_ascending = !app_state->is_ascending;
            }
            else
            {
                app_state->selected_column = 1;
                app_state->is_ascending = true;
            }
        }
        else if (pointInRect(x, y, app_state->header_ppid))
        {
            if (app_state->selected_column == 2)
            {
                app_state->is_ascending = !app_state->is_ascending;
            }
            else
            {
                app_state->selected_column = 2;
                app_state->is_ascending = true;
            }
        }
        else if (pointInRect(x, y, app_state->header_state))
        {
            if (app_state->selected_column == 3)
            {
                app_state->is_ascending = !app_state->is_ascending;
            }
            else
            {
                app_state->selected_column = 3;
                app_state->is_ascending = true;
            }
        }
        else if (pointInRect(x, y, app_state->header_mem))
        {
            if (app_state->selected_column == 4)
            {
                app_state->is_ascending = !app_state->is_ascending;
            }
            else
            {
                app_state->selected_column = 4;
                app_state->is_ascending = true;
            }
        }

        clearGProcesses(app_state->graphic_entries);
        populateProcesses(renderer, app_state);
    }
    else if (event->type == SDL_MOUSEWHEEL)
    {

        int scroll_amount = 20 * event->wheel.y;
        int new_offset = data_ptr->scroll_offset + scroll_amount;

        int total_list_height = data_ptr->graphic_entries.size() * 25;
        int max_negative_scroll = -(total_list_height - (HEIGHT - 100));

        if (max_negative_scroll > 0)
            max_negative_scroll = 0;

        if (new_offset > 0)
        {
            new_offset = 0;
        }
        else if (new_offset < max_negative_scroll)
        {
            new_offset = max_negative_scroll;
        }

        int actual_change = new_offset - data_ptr->scroll_offset;
        data_ptr->scroll_offset = new_offset;

        for (int i = 0; i < data_ptr->graphic_entries.size(); i++)
        {
            data_ptr->graphic_entries[i]->icon_pos.y += actual_change;
            data_ptr->graphic_entries[i]->pid_pos.y += actual_change;
            data_ptr->graphic_entries[i]->name_pos.y += actual_change;
            data_ptr->graphic_entries[i]->ppid_pos.y += actual_change;
            data_ptr->graphic_entries[i]->state_pos.y += actual_change;
            data_ptr->graphic_entries[i]->mem_pos.y += actual_change;
        }
    }
}

void render(SDL_Renderer *renderer, AppData *data_ptr)
{
    SDL_SetRenderDrawColor(renderer, 240, 240, 245, 255);
    SDL_RenderClear(renderer);

    for (int i = 0; i < data_ptr->graphic_entries.size(); i++)
    {
        if (data_ptr->graphic_entries[i]->pid_pos.y < 40)
            continue;

        if (data_ptr->graphic_entries[i]->icon)
        {
            SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->icon, NULL, &(data_ptr->graphic_entries[i]->icon_pos));
        }

        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->pid_tex, NULL, &(data_ptr->graphic_entries[i]->pid_pos));
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->name_tex, NULL, &(data_ptr->graphic_entries[i]->name_pos));
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->ppid_tex, NULL, &(data_ptr->graphic_entries[i]->ppid_pos));
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->state_tex, NULL, &(data_ptr->graphic_entries[i]->state_pos));
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->mem_tex, NULL, &(data_ptr->graphic_entries[i]->mem_pos));
    }

    SDL_Rect header_bg = {0, 0, WIDTH, 40};
    SDL_SetRenderDrawColor(renderer, 50, 60, 70, 255);
    SDL_RenderFillRect(renderer, &header_bg);

    SDL_Color head_color = {255, 255, 255};
    SDL_Surface *s_pid = TTF_RenderText_Solid(data_ptr->font, "PID", head_color);
    SDL_Surface *s_name = TTF_RenderText_Solid(data_ptr->font, "NAME", head_color);
    SDL_Surface *s_ppid = TTF_RenderText_Solid(data_ptr->font, "PPID", head_color);
    SDL_Surface *s_state = TTF_RenderText_Solid(data_ptr->font, "STATE", head_color);
    SDL_Surface *s_mem = TTF_RenderText_Solid(data_ptr->font, "MEMORY (MB)", head_color);

    SDL_Texture *t_pid = SDL_CreateTextureFromSurface(renderer, s_pid);
    SDL_Texture *t_name = SDL_CreateTextureFromSurface(renderer, s_name);
    SDL_Texture *t_ppid = SDL_CreateTextureFromSurface(renderer, s_ppid);
    SDL_Texture *t_state = SDL_CreateTextureFromSurface(renderer, s_state);
    SDL_Texture *t_mem = SDL_CreateTextureFromSurface(renderer, s_mem);

    SDL_Rect r_pid = {data_ptr->header_pid.x, 10, s_pid->w, s_pid->h};
    SDL_Rect r_name = {data_ptr->header_name.x, 10, s_name->w, s_name->h};
    SDL_Rect r_ppid = {data_ptr->header_ppid.x, 10, s_ppid->w, s_ppid->h};
    SDL_Rect r_state = {data_ptr->header_state.x, 10, s_state->w, s_state->h};
    SDL_Rect r_mem = {data_ptr->header_mem.x, 10, s_mem->w, s_mem->h};

    SDL_RenderCopy(renderer, t_pid, NULL, &r_pid);
    SDL_RenderCopy(renderer, t_name, NULL, &r_name);
    SDL_RenderCopy(renderer, t_ppid, NULL, &r_ppid);
    SDL_RenderCopy(renderer, t_state, NULL, &r_state);
    SDL_RenderCopy(renderer, t_mem, NULL, &r_mem);

    SDL_FreeSurface(s_pid);
    SDL_FreeSurface(s_name);
    SDL_FreeSurface(s_ppid);
    SDL_FreeSurface(s_state);
    SDL_FreeSurface(s_mem);
    SDL_DestroyTexture(t_pid);
    SDL_DestroyTexture(t_name);
    SDL_DestroyTexture(t_ppid);
    SDL_DestroyTexture(t_state);
    SDL_DestroyTexture(t_mem);

    SDL_RenderPresent(renderer);
}

void sortData(AppData *app_state)
{
    // Sorting logic based on selected column and order and calling the comparison function

    // Sorting by PID
    if (app_state->selected_column == 0)
    {
        if (app_state->is_ascending == true)
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpPID);
        }
        else
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpPIDDesc);
        }
    }
    // Sorting by NAME
    else if (app_state->selected_column == 1)
    {
        if (app_state->is_ascending == true)
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpName);
        }
        else
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpNameDesc);
        }
    }
    // Sorting by Parent PID
    else if (app_state->selected_column == 2)
    {
        if (app_state->is_ascending == true)
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpPPID);
        }
        else
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpPPIDDesc);
        }
    }
    // Sorting by STATE for the state column
    else if (app_state->selected_column == 3)
    {
        if (app_state->is_ascending == true)
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpState);
        }
        else
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpStateDesc);
        }
    }
    // Sorting by MEMORY
    else if (app_state->selected_column == 4)
    {
        if (app_state->is_ascending == true)
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpMem);
        }
        else
        {
            std::sort(app_state->entries.begin(), app_state->entries.end(), cmpMemDesc);
        }
    }
}
void populateProcesses(SDL_Renderer *renderer, AppData *data_ptr)
{
    listProcesses(data_ptr->entries);
    sortData(data_ptr);

    SDL_Color color = {20, 20, 20};
    char buffer[64];

    for (int i = 0; i < data_ptr->entries.size(); i++)
    {
        GProcess *g_entry = new GProcess();
        int base_y = 50 + (25 * i) + data_ptr->scroll_offset;

        std::string p_name = data_ptr->entries[i]->name;
        if (p_name.find("ssh") != std::string::npos || p_name.find("Network") != std::string::npos || p_name.find("wpa") != std::string::npos)
        {
            g_entry->icon = data_ptr->icon_network;
        }
        else if (p_name.find("systemd") != std::string::npos || p_name.find("kworker") != std::string::npos)
        {
            g_entry->icon = data_ptr->icon_system;
        }
        else
        {
            g_entry->icon = data_ptr->icon_default;
        }
        g_entry->icon_pos = {10, base_y, 20, 20};

        snprintf(buffer, 64, "%d", data_ptr->entries[i]->pid);
        SDL_Surface *s_pid = TTF_RenderText_Solid(data_ptr->font, buffer, color);
        g_entry->pid_tex = SDL_CreateTextureFromSurface(renderer, s_pid);
        g_entry->pid_pos = {40, base_y, s_pid->w, s_pid->h};
        SDL_FreeSurface(s_pid);

        SDL_Surface *s_name = TTF_RenderText_Solid(data_ptr->font, data_ptr->entries[i]->name.c_str(), color);
        g_entry->name_tex = SDL_CreateTextureFromSurface(renderer, s_name);
        g_entry->name_pos = {120, base_y, s_name->w, s_name->h};
        SDL_FreeSurface(s_name);

        snprintf(buffer, 64, "%d", data_ptr->entries[i]->ppid);
        SDL_Surface *s_ppid = TTF_RenderText_Solid(data_ptr->font, buffer, color);
        g_entry->ppid_tex = SDL_CreateTextureFromSurface(renderer, s_ppid);
        g_entry->ppid_pos = {340, base_y, s_ppid->w, s_ppid->h};
        SDL_FreeSurface(s_ppid);

        SDL_Surface *s_state = TTF_RenderText_Solid(data_ptr->font, data_ptr->entries[i]->state.c_str(), color);
        g_entry->state_tex = SDL_CreateTextureFromSurface(renderer, s_state);
        g_entry->state_pos = {430, base_y, s_state->w, s_state->h};
        SDL_FreeSurface(s_state);

        snprintf(buffer, 64, "%lu", data_ptr->entries[i]->memory_kb / 1024);
        SDL_Surface *s_mem = TTF_RenderText_Solid(data_ptr->font, buffer, color);
        g_entry->mem_tex = SDL_CreateTextureFromSurface(renderer, s_mem);
        g_entry->mem_pos = {510, base_y, s_mem->w, s_mem->h};
        SDL_FreeSurface(s_mem);

        data_ptr->graphic_entries.push_back(g_entry);
    }
}

void listProcesses(std::vector<ProcessEntry *> &entries)
{
    for (auto e : entries)
        delete e;
    entries.clear();

    for (const auto &entry : std::filesystem::directory_iterator("/proc"))
    {
        if (!entry.is_directory())
            continue;
        std::string dir_name = entry.path().filename().string();
        if (!std::all_of(dir_name.begin(), dir_name.end(), ::isdigit))
            continue;

        ProcessEntry *p_entry = new ProcessEntry();
        try
        {
            p_entry->pid = std::stoi(dir_name);
        }
        catch (...)
        {
            delete p_entry;
            continue;
        }

        std::ifstream stat_file(entry.path() / "stat");
        if (stat_file.is_open())
        {
            std::string pid_str, comm, state;
            int ppid = 0;

            stat_file >> pid_str >> comm >> state >> ppid;

            if (comm.length() >= 2)
            {
                p_entry->name = comm.substr(1, comm.length() - 2);
            }
            if (p_entry->name.empty())
                p_entry->name = "Unknown";

            p_entry->state = state.empty() ? "-" : state;
            p_entry->ppid = ppid;
        }
        else
        {
            p_entry->name = "Unknown";
            p_entry->state = "-";
        }

        std::ifstream statm_file(entry.path() / "statm");
        if (statm_file.is_open())
        {
            long size, resident;
            statm_file >> size >> resident;
            p_entry->memory_kb = resident * 4;
        }

        entries.push_back(p_entry);
    }
}

void clearGProcesses(std::vector<GProcess *> &graphic_entries)
{
    for (int i = 0; i < graphic_entries.size(); i++)
    {
        SDL_DestroyTexture(graphic_entries[i]->pid_tex);
        SDL_DestroyTexture(graphic_entries[i]->name_tex);
        SDL_DestroyTexture(graphic_entries[i]->ppid_tex);
        SDL_DestroyTexture(graphic_entries[i]->state_tex);
        SDL_DestroyTexture(graphic_entries[i]->mem_tex);
        delete graphic_entries[i];
    }
    graphic_entries.clear();
}

bool pointInRect(int x, int y, SDL_Rect &rect)
{
    return (x >= rect.x && x <= rect.x + rect.w &&
            y >= rect.y && y <= rect.y + rect.h);
}

bool cmpPID(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->pid < b->pid)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpPIDDesc(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->pid > b->pid)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpName(const ProcessEntry *a, const ProcessEntry *b)
{
    if (strcasecmp(a->name.c_str(), b->name.c_str()) < 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpNameDesc(const ProcessEntry *a, const ProcessEntry *b)
{
    if (strcasecmp(a->name.c_str(), b->name.c_str()) > 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpPPID(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->ppid < b->ppid)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpPPIDDesc(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->ppid > b->ppid)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpState(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->state < b->state)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpStateDesc(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->state > b->state)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpMem(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->memory_kb < b->memory_kb)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool cmpMemDesc(const ProcessEntry *a, const ProcessEntry *b)
{
    if (a->memory_kb > b->memory_kb)
    {
        return true;
    }
    else
    {
        return false;
    }
}
void quit(AppData *data_ptr)
{
    clearGProcesses(data_ptr->graphic_entries);

    SDL_DestroyTexture(data_ptr->icon_default);
    SDL_DestroyTexture(data_ptr->icon_system);
    SDL_DestroyTexture(data_ptr->icon_network);

    for (auto e : data_ptr->entries)
        delete e;
    data_ptr->entries.clear();
    TTF_CloseFont(data_ptr->font);
}