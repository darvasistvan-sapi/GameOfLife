// GLEW
#include <GL/glew.h>

// SDL
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

// ImGui
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>

// standard
#include <iostream>
#include <sstream>
#include <filesystem>

#include "MyApp.h"

#ifdef _WIN32
// https://developer.download.nvidia.com/devzone/devcenter/gamegraphics/files/OptimusRenderingPolicies.pdf
extern "C" __declspec( dllexport ) unsigned long NvOptimusEnablement = 0x00000001;
// https://gpuopen.com/learn/amdpowerxpressrequesthighperformance/
extern "C" __declspec( dllexport ) unsigned long AmdPowerXpressRequestHighPerformance = 0x00000001;
#endif


int main( int argc, char* args[] )
{
    SDL_SetLogPriority(SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_ERROR);

    if ( !SDL_Init( SDL_INIT_VIDEO ) )
    {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[SDL initialization] Error during the SDL initialization: %s", SDL_GetError());
        return 1;
    }

    std::atexit(SDL_Quit);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef _DEBUG 
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
#endif 

    SDL_GL_SetAttribute(SDL_GL_BUFFER_SIZE,         32);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE,            8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE,          8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,           8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,          8);

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,    1);
    
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,        24);

    SDL_Window *win = nullptr;
    win = SDL_CreateWindow("Hello SDL&OpenGL!",
                            1280,                
                            720,                
                            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

    if (win == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[Window creation] Error during the SDL initialization: %s", SDL_GetError());
        return 1;
    }


    SDL_GLContext    context = SDL_GL_CreateContext(win);
    if (context == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[OGL context creation] Error during the creation of the OGL context: %s", SDL_GetError());
        return 1;
    }    

    SDL_GL_SetSwapInterval(1);

    GLenum error = glewInit();
    if ( error != GLEW_OK )
    {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[GLEW] Error during the initialization of glew.");
        return 1;
    }

    int glVersion[2] = {-1, -1}; 
    glGetIntegerv(GL_MAJOR_VERSION, &glVersion[0]); 
    glGetIntegerv(GL_MINOR_VERSION, &glVersion[1]); 

    const char* renderer     = reinterpret_cast<const char*>(glGetString( GL_RENDERER ));
    const char* glsl_version = reinterpret_cast<const char*>(glGetString( GL_SHADING_LANGUAGE_VERSION ));

    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Running OpenGL %d.%d", glVersion[0], glVersion[1]);
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Renderer: %s", renderer);
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "GLSL version: %s", glsl_version);

    if ( glVersion[0] == -1 && glVersion[1] == -1 )
    {
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow( win );

        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[OGL context creation] Error during the inialization of the OGL context! Maybe one of the SDL_GL_SetAttribute(...) calls is erroneous.");
        
        return 1;
    }

    std::stringstream window_title;
    window_title << "OpenGL " << glVersion[0] << "." << glVersion[1];
    SDL_SetWindowTitle(win, window_title.str().c_str());

    //Imgui init
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGui::StyleColorsDark();

    ImGui_ImplSDL3_InitForOpenGL(win, context);
    ImGui_ImplOpenGL3_Init();

    const std::string fontPath = "C:\\Windows\\Fonts\\arial.ttf";
    
    const float fontSize = 14.0f * SDL_GetWindowDisplayScale(win);
    
    if (std::filesystem::exists(fontPath)) {
        ImGui::GetIO().Fonts->AddFontFromFileTTF(fontPath.c_str(), fontSize);
    }
    else {
        ImFontConfig config;
        config.SizePixels = fontSize;
        ImGui::GetIO().Fonts->AddFontDefault(&config);
    }

    {
        CMyApp app;
        if (!app.Init())
        {
            SDL_GL_DestroyContext(context);
            SDL_DestroyWindow(win);
            SDL_LogError(SDL_LOG_CATEGORY_ERROR, "[app.Init] Error during the initialization of the application!");
            return 1;
        }

        bool quit = false;

        bool ShowImGui = true;

        while (!quit)
        {
            SDL_Event ev;

            while ( SDL_PollEvent(&ev) )
            {
                ImGui_ImplSDL3_ProcessEvent(&ev);
                bool is_mouse_captured    = ImGui::GetIO().WantCaptureMouse;
                bool is_keyboard_captured = ImGui::GetIO().WantCaptureKeyboard;

                switch (ev.type)
                {
                    case SDL_EVENT_QUIT:
                        quit = true;
                        break;
                    case SDL_EVENT_KEY_DOWN:
                        if ( ev.key.key == SDLK_ESCAPE )
                            quit = true;

                        if ( ( ev.key.key == SDLK_RETURN )
                             && ( ev.key.mod & SDL_KMOD_ALT )
                             && !( ev.key.mod & ( SDL_KMOD_SHIFT | SDL_KMOD_CTRL | SDL_KMOD_GUI ) ) )
                        {
                            Uint32 FullScreenSwitchFlag = ( SDL_GetWindowFlags( win ) & SDL_WINDOW_FULLSCREEN ) ? 0 : SDL_WINDOW_FULLSCREEN;
                            SDL_SetWindowFullscreen( win, FullScreenSwitchFlag );
                            is_keyboard_captured = true;
                        }
                        
                        if ( ( ev.key.key == SDLK_F1 )
                             && ( ev.key.mod & SDL_KMOD_CTRL )
                             && !( ev.key.mod & ( SDL_KMOD_SHIFT | SDL_KMOD_ALT | SDL_KMOD_GUI ) ) )
                        {
                            ShowImGui = !ShowImGui;
                            is_keyboard_captured = true;
                        }
                        break;
                    case SDL_EVENT_KEY_UP:
                        break;
                    case SDL_EVENT_MOUSE_BUTTON_DOWN:
                        break;
                    case SDL_EVENT_MOUSE_BUTTON_UP:
                        break;
                    case SDL_EVENT_MOUSE_WHEEL:
                        if ( !is_mouse_captured )
                            app.MouseWheel(ev.wheel);
                        break;
                    case SDL_EVENT_MOUSE_MOTION:
                        if ( !is_mouse_captured )
                            app.MouseMove(ev.motion);
                        break;
                    case SDL_EVENT_WINDOW_RESIZED:
                    case SDL_EVENT_WINDOW_SHOWN:
                        int w, h;
                        SDL_GetWindowSize( win, &w, &h );
                        app.Resize( w, h );
                        break;
                }
            }


            static Uint64 LastTick = SDL_GetTicks();
            Uint64 CurrentTick = SDL_GetTicks();
            SUpdateInfo updateInfo
            { 
                static_cast<float>(CurrentTick) / 1000.0f, 
                static_cast<float>(CurrentTick - LastTick) / 1000.0f 
            };
            LastTick = CurrentTick;

            app.Update( updateInfo );
            app.Render();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplSDL3_NewFrame();

            ImGui::NewFrame();
            if ( ShowImGui) app.RenderGUI();
            ImGui::Render();

            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            SDL_GL_SwapWindow(win);
        }

        app.Clean();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow( win );

    return 0;
}