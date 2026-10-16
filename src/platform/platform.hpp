#pragma once
#include <functional>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <string>
#include <vulkan/vulkan_raii.hpp>

class Platform{
private:
    GLFWwindow* window;
    Platform();
    
    uint32_t      windowWidth;
    uint32_t      windowHeight; 
    std::string   windowName; 
    std::unordered_map<int, std::function<void()>> keyCallbacks;
    std::function<void(int, int)> resize_cb;
    std::function<void(double, double)> scroll_cb;
    std::function<void(double, double)> cursor_cb;
    static void keyCallbackDispatch(GLFWwindow* window, int key, int scancode,
        int action, int mode);
    static void scrollCallbackDispatch(GLFWwindow* w, double yoff, double xoff);
    static void cursorCallbackDispatch(GLFWwindow* w, double ypos, double xpos);
     
public:
    // keeping deleted methods public 
    // this results in better error handling
    Platform(Platform const&)     = delete;
    void operator= (Platform const&)   = delete;
    ~Platform();

    static Platform* getInstance();
    bool Init(
        uint32_t                width
        , uint32_t              height 
        , std::string           name 
        , std::function<void(double, double)> cursorCallback = nullptr 
        , std::function<void(double, double)> scrollCallback = nullptr 
        , GLFWmonitor*          monitor = nullptr 
        , GLFWwindow*           share   = nullptr 
    );
    void SetKey(int key, std::function<void()> callback);
    void Cleanup();

    void Close() { glfwSetWindowShouldClose(window, GLFW_TRUE); }
    bool ShouldClose() { return glfwWindowShouldClose(window); }
    void Wait() { glfwWaitEvents(); }
    void Poll() { glfwPollEvents(); }
    void setScrollCallback(std::function<void(double, double)> cb) {
        this->scroll_cb = (std::move(cb)); }
    void setCursorCallback(std::function<void(double, double)> cb) {
        this->cursor_cb = (std::move(cb)); }

    bool createWindowSurface(vk::raii::Instance* instance, VkSurfaceKHR* surface);
    void* getWindowUserPointer();
    void setWindowUserPointer(void* renderer);
    void setResizeCallback(std::function<void(int, int)> cb);
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);

    std::pair<uint32_t, const char**> getPlatformExtensions();
    void getFramebufferSize(int* width, int* height);
    GLFWwindow* getWindow() const {return window;}
};
