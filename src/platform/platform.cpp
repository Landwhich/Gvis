#include "platform.hpp"
#include <stdexcept>
#include <utility>

// private:
Platform::Platform() { 
    if (!glfwInit())
        throw std::runtime_error("failed to instantiate glfw");
    window = nullptr; 
}

// public:
Platform* Platform::getInstance(){
    static Platform instance;
    return &instance;
}

Platform::~Platform() {
    Cleanup(); 
    glfwTerminate();
}

void Platform::keyCallbackDispatch(
    GLFWwindow* window, 
    int key, int scancode,
    int action, int mode
) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    auto* self = static_cast<Platform*>(glfwGetWindowUserPointer(window));
    auto it = self->keyCallbacks.find(key);
    if (it != self->keyCallbacks.end() && it->second) it->second();
}

void Platform::scrollCallbackDispatch(GLFWwindow* w, double yoff, double xoff) {
    auto* self = static_cast<Platform*>(glfwGetWindowUserPointer(w));
    if (self && self->scroll_cb) self->scroll_cb(yoff, xoff);
}

void Platform::cursorCallbackDispatch(GLFWwindow* w, double ypos, double xpos) {
    auto* self = static_cast<Platform*>(glfwGetWindowUserPointer(w));
    if (self && self->cursor_cb) self->cursor_cb(ypos, xpos);
}

bool Platform::Init(
    uint32_t        width
    , uint32_t      height 
    , std::string   name 
    , std::function<void(double, double)> cursorCallback 
    , std::function<void(double, double)> scrollCallback 
    , GLFWmonitor*  monitor 
    , GLFWwindow*   share 
) { 
    if (this->window) { return EXIT_FAILURE; }
    this->windowWidth  = width;
    this->windowHeight = height;
    this->windowName   = name;

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    this->window = glfwCreateWindow(width, height, name.c_str(), monitor, share);
    if (!this->window) { return EXIT_FAILURE; }

    this->scroll_cb = std::move(scrollCallback); 
    this->cursor_cb = std::move(cursorCallback); 
    // setting internal callbacks
    glfwSetKeyCallback(this->window, keyCallbackDispatch); 
    glfwSetScrollCallback(this->window, this->scrollCallbackDispatch);
    glfwSetCursorPosCallback(this->window, this->cursorCallbackDispatch);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    return EXIT_SUCCESS;
}

void* Platform::getWindowUserPointer(){
    return glfwGetWindowUserPointer(this->window);
}

void Platform::setWindowUserPointer(void* renderer){
    glfwSetWindowUserPointer(window, renderer);
}

// Platform still owns the one GLFW callback slot
void Platform::setResizeCallback(std::function<void(int, int)> cb) {
    resize_cb = std::move(cb);
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, &Platform::framebufferSizeCallback);
}

void Platform::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    auto* platform = static_cast<Platform*>(glfwGetWindowUserPointer(window));
    if (platform && platform->resize_cb) platform->resize_cb(width, height);
}

std::pair<uint32_t, const char**> Platform::getPlatformExtensions(){
    uint32_t glfwExtensionCount;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

    return  {glfwExtensionCount, glfwExtensions}; 
}

bool Platform::createWindowSurface(vk::raii::Instance* instance, VkSurfaceKHR* surface){
    if (glfwCreateWindowSurface(**instance, this->window, nullptr, surface)){
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

void Platform::SetKey(int key, std::function<void()> callback){
    keyCallbacks[key] = std::move(callback);
} 

void Platform::getFramebufferSize(int* width, int* height){
    glfwGetFramebufferSize(this->window, width, height);
}

void Platform::Cleanup(){
    if (this->window) glfwDestroyWindow(this->window);
    this->window = nullptr;
}
