#pragma once

#include <iostream>
#include <filesystem>
#include <thread>
#include <chrono>
#include <vector>
#include <algorithm>
#include <functional>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>
#include <tchar.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#include <ctime>

#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#define IMGUI_DISABLE_DEFAULT_FONT
#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS

#include <camera.h>
#include <config.h>

bool firstMouse = true;

// exepath
std::string getExecutableDir(){
     char path[MAX_PATH];
     DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
     if (length == 0 || length == MAX_PATH)
     {
          throw std::runtime_error("Failed to get executable path.");
     }

     std::string exePath(path);
     size_t pos = exePath.find_last_of("\\/");
     if (pos != std::string::npos)
     {
          return exePath.substr(0, pos);
     }
     return exePath; // fallback
}

std::string exeDir = getExecutableDir();

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void processInput(GLFWwindow *window);

bool findMenuText(HMENU hMenu, UINT id, wchar_t *buf, int bufSize)
{
     int count = GetMenuItemCount(hMenu);
     for (int i = 0; i < count; i++)
     {
          HMENU sub = GetSubMenu(hMenu, i);
          if (sub)
          {
               if (findMenuText(sub, id, buf, bufSize))
                    return true;
          }
          else if (GetMenuItemID(hMenu, i) == id)
          {
               GetMenuStringW(hMenu, i, buf, bufSize, MF_BYPOSITION);
               return true;
          }
     }
     return false;
}

HWND hwnd;

std::string songsLocation = "/sound/";

// get all songs in folder with UTF-16
std::vector<std::filesystem::path> listSoundFiles(const std::string &dir)
{
     std::vector<std::filesystem::path> files;
     for (const auto &entry : std::filesystem::directory_iterator(dir))
     {
          if (entry.is_regular_file())
               files.push_back(entry.path());
     }
     return files;
}

std::vector<std::filesystem::path> songPaths = listSoundFiles(exeDir + songsLocation);

std::filesystem::path currentSongPath, prevSongPath;

void playRandomSongNow()
{
     if (prevSongPath.empty())
     {
          currentSongPath = songPaths[rand() % songPaths.size()];
     }
     else
     {
          // songPaths but without the previously played song
          std::vector<std::filesystem::path> songPathsOptions = songPaths;
          auto new_end = std::remove(songPathsOptions.begin(), songPathsOptions.end(), prevSongPath);
          songPathsOptions.erase(new_end, songPathsOptions.end());

          currentSongPath = songPathsOptions[rand() % songPathsOptions.size()];
     }

     mciSendStringW(L"close bgmusic", NULL, 0, NULL);

     // use the wide MCI API with the path's native wstring so non-ASCII filenames
     // reach MCI unmodified instead of being downgraded to the ANSI codepage
     std::wstring openCommand = L"open \"" + currentSongPath.wstring() + L"\" type mpegvideo alias bgmusic";
     DWORD openResult = mciSendStringW(openCommand.c_str(), NULL, 0, NULL);
     std::wcerr << L"Now playing: " << currentSongPath.filename().wstring() << std::endl;
     if (openResult != 0)
     {
          wchar_t mciError[256];
          mciGetErrorStringW(openResult, mciError, 256);
          std::wcerr << L"Error: Could not open sound: " << mciError << std::endl;
          return;
     }

     DWORD playResult = mciSendStringW(L"play bgmusic notify", NULL, 0, hwnd);
     if (playResult != 0)
     {
          wchar_t mciError[256];
          mciGetErrorStringW(playResult, mciError, 256);
          std::wcerr << L"Error: Could not play sound: " << mciError << std::endl;
     }
     prevSongPath = currentSongPath;
}

void playRandomSong()
{
     int delaySeconds = (rand() % 5) + 1;
     std::thread([delaySeconds]()
     {
          srand(time(0));
          std::this_thread::sleep_for(std::chrono::seconds(delaySeconds));
          playRandomSongNow(); 
     }).detach();
}

WNDPROC g_prevWndProc;
GLFWwindow *g_window = nullptr;
// Renders and presents one frame; assigned once GL setup finishes so WM_SIZE can force a redraw
std::function<void()> g_renderFrame;
bool showImGuiDemo = false;

GLFWwindow *window;

#define IDM_wireframe 1000
#define IDM_fog 1001
#define IDM_vig 1002
#define IDM_bloom 1003
#define IDM_pixel 1004
#define IDM_4 1005
#define IDM_lighting 1006

LRESULT CALLBACK
WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
     switch (msg)
     {
     case WM_GETMINMAXINFO: // minimum window size
     {
          MINMAXINFO *mmi = (MINMAXINFO *)lParam;
          mmi->ptMinTrackSize.x = 1200;
          mmi->ptMinTrackSize.y = 1000;
          return 0;
     }
     case WM_SIZE:
     {
          // forward first so GLFW's own wndproc runs and fires framebuffer_size_callback
          LRESULT result = CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
          if (wParam != SIZE_MINIMIZED && g_renderFrame)
          {
               g_renderFrame();
               glfwSwapBuffers(g_window);
          }
          return result;
     }
     case MM_MCINOTIFY:
          if (wParam == MCI_NOTIFY_SUCCESSFUL)
          {
               playRandomSong();
          }
          break;
     }
     if (msg == WM_COMMAND)
     {
          HINSTANCE hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtr(hwnd, GWLP_HINSTANCE));
          UINT id = LOWORD(wParam);
          switch (id)
          {
          case IDM_wireframe:
               GLint mode[2];
               glGetIntegerv(GL_POLYGON_MODE, mode);
               if (mode[0] == GL_LINE)
                    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
               else
                    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
               break;
          case IDM_fog:
          case IDM_bloom:
          case IDM_vig:
          case IDM_lighting:
          case IDM_pixel:
          {
               showImGuiDemo = true;
               if (g_renderFrame)
               {
                    g_renderFrame();
                    glfwSwapBuffers(g_window);
               }
               break;
          }
          }
     }
     return CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
     // prevent crash if minimized
     if (width == 0 || height == 0)
          return;

     glViewport(0, 0, width, height);
     SCR_WIDTH = width;
     SCR_HEIGHT = height;
     lowResWidth = SCR_WIDTH / pixelScale;
     lowResHeight = SCR_HEIGHT / pixelScale;

     // resize color buffer
     glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
     }

     // resize pixel buffer
     glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);
     glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glBindRenderbuffer(GL_RENDERBUFFER, pixelRBO);
     glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, lowResWidth, lowResHeight);

     // resize bloom buffer
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
          glBindTexture(GL_TEXTURE_2D, pingpongBuffer[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
     }

     glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// process all input
void processInput(GLFWwindow *window)
{
     bool escIsPressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
     int mouseState = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
     bool locked = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
     if (escIsPressed && locked)
     {
          glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
     }
     if (mouseState == GLFW_PRESS && !locked)
     {
          double x, y;
          glfwGetCursorPos(window, &x, &y);
          lastX = (float)x;
          lastY = (float)y;
          firstMouse = false;
          glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
     }

     if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
          camera.ProcessKeyboard(FORWARD, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
          camera.ProcessKeyboard(BACKWARD, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
          camera.ProcessKeyboard(LEFT, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
          camera.ProcessKeyboard(RIGHT, deltaTime);

     static bool shiftWasPressed = false;
     bool shiftPressed = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
     if (shiftPressed && !shiftWasPressed)
          camera.IncreaseSpeed();
     if (!shiftPressed)
          camera.ResetSpeed();
     shiftWasPressed = shiftPressed;
}

void mouse_callback(GLFWwindow *window, double xposIn, double yposIn)
{
     if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED)
          return;
     float xpos = static_cast<float>(xposIn);
     float ypos = static_cast<float>(yposIn);

     if (firstMouse)
     {
          lastX = xpos;
          lastY = ypos;
          firstMouse = false;
     }

     float xoffset = xpos - lastX;
     float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

     lastX = xpos;
     lastY = ypos;

     camera.ProcessMouseMovement(xoffset, yoffset);
}

void attachMenu(HWND hwnd)
{
     HMENU menubar = CreateMenu();
     HMENU subMenu = CreatePopupMenu();

     AppendMenuW(menubar, MF_STRING, IDM_wireframe, L"Toggle wireframe");
     AppendMenuW(menubar, MF_STRING, IDM_lighting, L"Lighting");
     AppendMenuW(menubar, MF_POPUP, IDM_fog, L"Fog");
     AppendMenuW(menubar, MF_POPUP, (UINT_PTR)subMenu, L"Post-Processing");
     AppendMenuW(subMenu, MF_STRING, IDM_pixel, L"Resolution");
     AppendMenuW(subMenu, MF_STRING, IDM_vig, L"Vignette");
     // AppendMenuW(subMenu, MF_STRING, IDM_3, L"Darkness Effects");
     AppendMenuW(subMenu, MF_STRING, IDM_bloom, L"Bloom");
     // AppendMenuW(subMenu, MF_STRING, IDM_3, L"Chromatic Aberration");

     SetMenu(hwnd, menubar);

     // Subclass to receive WM_COMMAND
     g_prevWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
}

int initGlfw()
{
     glfwInit();
     glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
     glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
     glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

     // glfw window creation
     window = glfwCreateWindow(1200, 1000, "𝖘𝖆𝖉𝖌𝖗𝖑_𝟎𝟕'𝖘 𝖇𝖊𝖆𝖚𝖙𝖎𝖋𝖚𝖑 𝖘𝖙𝖞𝖑𝖎𝖟𝖊𝖉 𝖘𝖍𝖆𝖉𝖊𝖗", NULL, NULL);
     g_window = window;
     hwnd = glfwGetWin32Window(window);

     // menu
     attachMenu(hwnd);
     HINSTANCE hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtr(hwnd, GWLP_HINSTANCE));

     RECT clientRect;
     if (GetClientRect(hwnd, &clientRect))
     {
          SCR_WIDTH = clientRect.right - clientRect.left;
          SCR_HEIGHT = clientRect.bottom - clientRect.top;
     }
     else
     {
          std::cerr << "Failed to get client rect.\n";
     };

     lowResWidth = SCR_WIDTH / pixelScale;
     lowResHeight = SCR_HEIGHT / pixelScale;

     glfwMakeContextCurrent(window);
     glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
     glfwSetCursorPosCallback(window, mouse_callback);
     glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

     // glad: load all OpenGL function pointers
     if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
     {
          std::cout << "Failed to initialize GLAD" << std::endl;
          return -1;
     }
     return 0;
}

ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove;

void initImGui(){
     IMGUI_CHECKVERSION();
     ImGui::CreateContext();
     ImGui::StyleColorsClassic();
     ImGui_ImplGlfw_InitForOpenGL(window, true);
     ImGui_ImplOpenGL3_Init("#version 460");
}

void doImGui(){
     ImGui_ImplOpenGL3_NewFrame();
     ImGui_ImplGlfw_NewFrame();
     ImGui::NewFrame();

     ImGui::SetNextWindowSize(ImVec2(200, 280), ImGuiCond_FirstUseEver); // 5:7

     if (showImGuiDemo)
     {
          ImGui::Begin("Settings", NULL, window_flags);
          ImGui::Text("This is a sample window.");
          ImGui::End();
     }

     ImGui::Render();
     ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void setWindowRounding(){
     DWM_WINDOW_CORNER_PREFERENCE preference = DWMWCP_ROUNDSMALL;
     DwmSetWindowAttribute(
         hwnd,
         DWMWA_WINDOW_CORNER_PREFERENCE,
         &preference,
         sizeof(preference));
}

void setIcon(){
     std::string iconPath = exeDir + "/icon.ico";
     HICON hIcon = (HICON)LoadImage(
         NULL, iconPath.c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE);

     if (hIcon)
     {
          SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
          SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
     }
     else
     {
          MessageBox(hwnd, "Failed to load icon file.", "Error", MB_ICONERROR);
     }
}