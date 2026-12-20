#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <android_native_app_glue.h>
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include "renderer.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <glm/gtc/matrix_transform.hpp>
#include <memory>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <stdexcept>
#include <sys/stat.h>

namespace vrs {
#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "VrSculpting", __VA_ARGS__)
static void check(XrResult r, const char *call) {
    if (XR_FAILED(r))
        throw std::runtime_error(std::string(call) + " = " + std::to_string(r));
}
#define XR(call) check((call), #call)
static void require(bool b, const char *msg) {
    if (!b)
        throw std::runtime_error(msg);
}
static constexpr XrPosef identityPose{{0, 0, 0, 1}, {0, 0, 0}};
static vec3 pos(XrPosef p) {
    return {p.position.x, p.position.y, p.position.z};
}
static quat rotation(XrPosef p) {
    auto q = p.orientation;
    return {q.w, q.x, q.y, q.z};
}
static constexpr auto stereo = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;

struct Graphics {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLConfig config{};
    void init() {
        display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        require(eglInitialize(display, nullptr, nullptr), "eglInitialize");
        EGLint attrs[] = {EGL_RENDERABLE_TYPE,
                          EGL_OPENGL_ES3_BIT,
                          EGL_SURFACE_TYPE,
                          EGL_PBUFFER_BIT | EGL_WINDOW_BIT,
                          EGL_RED_SIZE,
                          8,
                          EGL_GREEN_SIZE,
                          8,
                          EGL_BLUE_SIZE,
                          8,
                          EGL_ALPHA_SIZE,
                          8,
                          EGL_SAMPLES,
                          0,
                          EGL_NONE};
        EGLint count = 0;
        require(eglChooseConfig(display, attrs, &config, 1, &count) && count > 0, "eglChooseConfig");
        EGLint cv[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
        context = eglCreateContext(display, config, EGL_NO_CONTEXT, cv);
        EGLint dims[] = {EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE};
        surface = eglCreatePbufferSurface(display, config, dims);
        require(context && surface && eglMakeCurrent(display, surface, surface, context),
                "eglMakeCurrent");
        LOG("%s", glGetString(GL_VERSION));
    }
    ~Graphics() {
        if (display == EGL_NO_DISPLAY)
            return;
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (surface)
            eglDestroySurface(display, surface);
        if (context)
            eglDestroyContext(display, context);
        eglTerminate(display);
    }
};
struct Eye {
    XrSwapchain chain{};
    std::vector<XrSwapchainImageOpenGLESKHR> images;
    int w = 0, h = 0;
    GLuint fbo = 0, depth = 0;
    void init(XrSession session, XrViewConfigurationView view, int64_t format) {
        w = view.recommendedImageRectWidth;
        h = view.recommendedImageRectHeight;
        XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        ci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
        ci.format = format;
        ci.width = w;
        ci.height = h;
        ci.mipCount = ci.arraySize = ci.faceCount = ci.sampleCount = 1;
        XR(xrCreateSwapchain(session, &ci, &chain));
        uint32_t count;
        XR(xrEnumerateSwapchainImages(chain, 0, &count, nullptr));
        images.resize(count, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
        XR(xrEnumerateSwapchainImages(chain, count, &count,
                                      reinterpret_cast<XrSwapchainImageBaseHeader *>(images.data())));
        glGenFramebuffers(1, &fbo);
        glGenRenderbuffers(1, &depth);
        glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
        LOG("Eye %d x %d, %u images", w, h, count);
    }
    void draw(XrView view, XrCompositionLayerProjectionView &layer, Renderer &renderer, Studio &studio,
              mat4 anchor) {
        uint32_t index;
        XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        XR(xrAcquireSwapchainImage(chain, &acquire, &index));
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wait.timeout = XR_INFINITE_DURATION;
        XR(xrWaitSwapchainImage(chain, &wait));
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, images[index].image,
                               0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        require(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                "Framebuffer incomplete");
        glViewport(0, 0, w, h);
        float nearZ = .025f;
        auto f = view.fov;
        mat4 projection =
            frustum(nearZ * std::tan(f.angleLeft), nearZ * std::tan(f.angleRight),
                    nearZ * std::tan(f.angleDown), nearZ * std::tan(f.angleUp), nearZ, 30.f);
        mat4 camera = translate(mat4(1), pos(view.pose)) * mat4_cast(rotation(view.pose));
        renderer.draw(studio, projection * inverse(camera) * anchor, vec3(inverse(anchor) * camera[3]));
        GLenum discard = GL_DEPTH_ATTACHMENT;
        glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &discard);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glFlush();
        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        XR(xrReleaseSwapchainImage(chain, &release));
        layer = {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW};
        layer.pose = view.pose;
        layer.fov = view.fov;
        layer.subImage = {chain, {{0, 0}, {w, h}}, 0};
    }
};

struct Controls {
    XrActionSet set{};
    XrAction aim{}, grip{}, trigger{}, hold{}, size{}, turn{}, a{}, b{}, x{}, y{}, buzz{};
    XrSpace pointer{}, hand{};
    void init(XrInstance instance, XrSession session) {
        XrActionSetCreateInfo ci{XR_TYPE_ACTION_SET_CREATE_INFO};
        strcpy(ci.actionSetName, "studio");
        strcpy(ci.localizedActionSetName, "VrSculpting");
        XR(xrCreateActionSet(instance, &ci, &set));
        std::vector<XrActionSuggestedBinding> bindings;
        auto path = [&](const char *s) {
            XrPath result;
            XR(xrStringToPath(instance, s, &result));
            return result;
        };
        auto action = [&](XrActionType type, const char *name, const char *binding) {
            XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
            strcpy(info.actionName, name);
            strcpy(info.localizedActionName, name);
            info.actionType = type;
            XrAction result;
            XR(xrCreateAction(set, &info, &result));
            bindings.push_back({result, path(binding)});
            return result;
        };
        aim = action(XR_ACTION_TYPE_POSE_INPUT, "aim", "/user/hand/right/input/aim/pose");
        grip = action(XR_ACTION_TYPE_POSE_INPUT, "grip", "/user/hand/left/input/grip/pose");
        trigger = action(XR_ACTION_TYPE_FLOAT_INPUT, "sculpt", "/user/hand/right/input/trigger/value");
        hold = action(XR_ACTION_TYPE_FLOAT_INPUT, "hold", "/user/hand/left/input/squeeze/value");
        size = action(XR_ACTION_TYPE_VECTOR2F_INPUT, "size", "/user/hand/right/input/thumbstick");
        turn = action(XR_ACTION_TYPE_VECTOR2F_INPUT, "turn", "/user/hand/left/input/thumbstick");
        a = action(XR_ACTION_TYPE_BOOLEAN_INPUT, "undo", "/user/hand/right/input/a/click");
        b = action(XR_ACTION_TYPE_BOOLEAN_INPUT, "redo", "/user/hand/right/input/b/click");
        x = action(XR_ACTION_TYPE_BOOLEAN_INPUT, "tool", "/user/hand/left/input/x/click");
        y = action(XR_ACTION_TYPE_BOOLEAN_INPUT, "center", "/user/hand/left/input/y/click");
        buzz = action(XR_ACTION_TYPE_VIBRATION_OUTPUT, "pulse", "/user/hand/right/output/haptic");
        XrInteractionProfileSuggestedBinding profile{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        profile.interactionProfile = path("/interaction_profiles/oculus/touch_controller");
        profile.countSuggestedBindings = bindings.size();
        profile.suggestedBindings = bindings.data();
        XR(xrSuggestInteractionProfileBindings(instance, &profile));
        XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
        attach.countActionSets = 1;
        attach.actionSets = &set;
        XR(xrAttachSessionActionSets(session, &attach));
        auto space = [&](XrAction act, XrSpace &out) {
            XrActionSpaceCreateInfo info{XR_TYPE_ACTION_SPACE_CREATE_INFO};
            info.action = act;
            info.poseInActionSpace = identityPose;
            XR(xrCreateActionSpace(session, &info, &out));
        };
        space(aim, pointer);
        space(grip, hand);
    }
    void pulse(XrSession session) {
        XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};
        info.action = buzz;
        XrHapticVibration vibe{XR_TYPE_HAPTIC_VIBRATION};
        vibe.duration = 19000000;
        vibe.frequency = XR_FREQUENCY_UNSPECIFIED;
        vibe.amplitude = .22f;
        xrApplyHapticFeedback(session, &info, reinterpret_cast<XrHapticBaseHeader *>(&vibe));
    }
    Input sample(XrSession session, XrSpace local, XrTime time, mat4 anchor) {
        Input input;
        XrActiveActionSet active{set, XR_NULL_PATH};
        XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
        sync.countActiveActionSets = 1;
        sync.activeActionSets = &active;
        if (xrSyncActions(session, &sync) != XR_SUCCESS)
            return input;
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};
        auto button = [&](XrAction act) {
            get.action = act;
            XrActionStateBoolean s{XR_TYPE_ACTION_STATE_BOOLEAN};
            XR(xrGetActionStateBoolean(session, &get, &s));
            return s.isActive && s.currentState;
        };
        auto analog = [&](XrAction act) {
            get.action = act;
            XrActionStateFloat s{XR_TYPE_ACTION_STATE_FLOAT};
            XR(xrGetActionStateFloat(session, &get, &s));
            return s.isActive ? s.currentState : 0.f;
        };
        auto stick = [&](XrAction act) {
            get.action = act;
            XrActionStateVector2f s{XR_TYPE_ACTION_STATE_VECTOR2F};
            XR(xrGetActionStateVector2f(session, &get, &s));
            auto axis = [](float v) { return std::abs(v) < .18f ? 0.f : v; };
            return s.isActive ? vec2(axis(s.currentState.x), axis(s.currentState.y)) : vec2(0);
        };
        auto locate = [&](XrSpace space, vec3 &p, quat &q) {
            XrSpaceLocation s{XR_TYPE_SPACE_LOCATION};
            XR(xrLocateSpace(space, local, time, &s));
            constexpr auto valid =
                XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
            if ((s.locationFlags & valid) != valid)
                return false;
            p = vec3(inverse(anchor) * vec4(pos(s.pose), 1));
            q = inverse(quat_cast(anchor)) * rotation(s.pose);
            return true;
        };
        quat right;
        input.tracked = locate(pointer, input.ray.o, right);
        if (input.tracked)
            input.ray.d = right * vec3(0, 0, -1);
        input.left = locate(hand, input.hand, input.rotation);
        input.trigger = analog(trigger);
        input.grip = analog(hold) > .45f;
        input.sizeFlow = stick(size);
        input.turnZoom = stick(turn);
        input.undo = button(a);
        input.redo = button(b);
        input.cycle = button(x);
        input.center = button(y);
        return input;
    }
};

struct Quest {
    Graphics gl;
    XrInstance instance{};
    XrSession session{};
    XrSpace local{};
    Eye eyes[2];
    Controls controls;
    std::unique_ptr<Renderer> renderer;
    Studio studio;
    bool running = false, focused = false, placed = false, exit = false;
    mat4 anchor{1};
    XrTime last = 0;
    unsigned saved = 0;

    explicit Quest(const std::string &dir) : studio(dir, true) {
        studio.prepareExample();
        studio.mesh.load(dir + "/sesion.vrs");
        saved = studio.mesh.revision;
    }
    void checkpoint() {
        if (saved != studio.mesh.revision) {
            if (studio.mesh.save(studio.dir + "/sesion.vrs"))
                saved = studio.mesh.revision;
            else
                LOG("Could not write checkpoint");
        }
    }
    ~Quest() {
        checkpoint();
        if (session)
            xrDestroySession(session);
        if (controls.set)
            xrDestroyActionSet(controls.set);
        if (instance)
            xrDestroyInstance(instance);
    }
    void init(ANativeActivity *activity) {
        PFN_xrInitializeLoaderKHR initLoader = nullptr;
        XR(xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR",
                                 reinterpret_cast<PFN_xrVoidFunction *>(&initLoader)));
        XrLoaderInitInfoAndroidKHR loader{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
        loader.applicationVM = activity->vm;
        loader.applicationContext = activity->clazz;
        XR(initLoader(reinterpret_cast<XrLoaderInitInfoBaseHeaderKHR *>(&loader)));
        XrInstanceCreateInfoAndroidKHR android{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};
        android.applicationVM = activity->vm;
        android.applicationActivity = activity->clazz;
        const char *extensions[] = {XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME,
                                    XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME};
        XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
        ci.next = &android;
        ci.enabledExtensionCount = 2;
        ci.enabledExtensionNames = extensions;
        strcpy(ci.applicationInfo.applicationName, "VrSculpting");
        ci.applicationInfo.applicationVersion = 1;
        ci.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
        XR(xrCreateInstance(&ci, &instance));
        XrSystemId system;
        XrSystemGetInfo sys{XR_TYPE_SYSTEM_GET_INFO};
        sys.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        XR(xrGetSystem(instance, &sys, &system));
        PFN_xrGetOpenGLESGraphicsRequirementsKHR requirements;
        XR(xrGetInstanceProcAddr(instance, "xrGetOpenGLESGraphicsRequirementsKHR",
                                 reinterpret_cast<PFN_xrVoidFunction *>(&requirements)));
        XrGraphicsRequirementsOpenGLESKHR required{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
        XR(requirements(instance, system, &required));
        gl.init();
        XrGraphicsBindingOpenGLESAndroidKHR binding{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};
        binding.display = gl.display;
        binding.config = gl.config;
        binding.context = gl.context;
        XrSessionCreateInfo info{XR_TYPE_SESSION_CREATE_INFO};
        info.next = &binding;
        info.systemId = system;
        XR(xrCreateSession(instance, &info, &session));
        controls.init(instance, session);
        XrReferenceSpaceCreateInfo ref{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        ref.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
        ref.poseInReferenceSpace = identityPose;
        XR(xrCreateReferenceSpace(session, &ref, &local));
        uint32_t count = 0;
        XR(xrEnumerateSwapchainFormats(session, 0, &count, nullptr));
        std::vector<int64_t> formats(count);
        XR(xrEnumerateSwapchainFormats(session, count, &count, formats.data()));
        auto supports = [&](int64_t f) {
            return std::find(formats.begin(), formats.end(), f) != formats.end();
        };
        bool srgb = supports(GL_SRGB8_ALPHA8);
        require(srgb || supports(GL_RGBA8), "No RGBA8 format");
        XrViewConfigurationView configs[2] = {{XR_TYPE_VIEW_CONFIGURATION_VIEW},
                                              {XR_TYPE_VIEW_CONFIGURATION_VIEW}};
        XR(xrEnumerateViewConfigurationViews(instance, system, stereo, 2, &count, configs));
        require(count == 2, "Stereo view count");
        for (int i = 0; i < 2; i++)
            eyes[i].init(session, configs[i], srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8);
        renderer = std::make_unique<Renderer>(srgb);
    }

    void events() {
        for (;;) {
            XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
            auto result = xrPollEvent(instance, &e);
            if (result == XR_EVENT_UNAVAILABLE)
                break;
            check(result, "xrPollEvent");
            if (e.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) {
                exit = true;
                break;
            }
            if (e.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING)
                placed = false;
            if (e.type != XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
                continue;
            auto state = reinterpret_cast<XrEventDataSessionStateChanged *>(&e)->state;
            LOG("Session state %d", int(state));
            if (focused && state != XR_SESSION_STATE_FOCUSED) {
                studio.tick({}, 0);
                checkpoint();
            }
            focused = state == XR_SESSION_STATE_FOCUSED;
            if (state == XR_SESSION_STATE_READY) {
                XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO};
                bi.primaryViewConfigurationType = stereo;
                XR(xrBeginSession(session, &bi));
                running = true;
            } else if (state == XR_SESSION_STATE_STOPPING) {
                XR(xrEndSession(session));
                running = false;
            } else if (state == XR_SESSION_STATE_EXITING || state == XR_SESSION_STATE_LOSS_PENDING)
                exit = true;
        }
    }
    void frame() {
        XrFrameWaitInfo wait{XR_TYPE_FRAME_WAIT_INFO};
        XrFrameState state{XR_TYPE_FRAME_STATE};
        XR(xrWaitFrame(session, &wait, &state));
        XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
        XR(xrBeginFrame(session, &begin));
        XrCompositionLayerProjectionView views[2]{};
        XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
        layer.space = local;
        layer.viewCount = 2;
        layer.views = views;
        auto base = reinterpret_cast<const XrCompositionLayerBaseHeader *>(&layer);
        XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
        end.displayTime = state.predictedDisplayTime;
        end.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        if (state.shouldRender) {
            XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
            locate.viewConfigurationType = stereo;
            locate.displayTime = end.displayTime;
            locate.space = local;
            XrViewState vs{XR_TYPE_VIEW_STATE};
            XrView v[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
            uint32_t count;
            XR(xrLocateViews(session, &locate, &vs, 2, &count, v));
            constexpr auto valid =
                XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT;
            if (count == 2 && (vs.viewStateFlags & valid) == valid) {
                Input input =
                    focused ? controls.sample(session, local, end.displayTime, anchor) : Input{};
                if (!placed || input.center) {
                    vec3 head = .5f * (pos(v[0].pose) + pos(v[1].pose));
                    vec3 forward = rotation(v[0].pose) * vec3(0, 0, -1);
                    anchor = rotate(translate(mat4(1), head), std::atan2(-forward.x, -forward.z),
                                    vec3(0, 1, 0));
                    placed = true;
                    input = Input{};
                    input.center = true;
                }
                float dt = last ? float(end.displayTime - last) * 1e-9f : 1.f / 72;
                studio.tick(input, dt);
                if (studio.pulse && focused)
                    controls.pulse(session);
                for (int i = 0; i < 2; i++)
                    eyes[i].draw(v[i], views[i], *renderer, studio, anchor);
                end.layerCount = 1;
                end.layers = &base;
            }
        }
        if (!end.layerCount && focused)
            studio.tick({}, 0);
        last = end.displayTime;
        XR(xrEndFrame(session, &end));
    }
};
static void pump(android_app *app, int timeout) {
    android_poll_source *source;
    int events;
    while (ALooper_pollOnce(timeout, nullptr, &events, reinterpret_cast<void **>(&source)) >= 0) {
        if (source)
            source->process(app, source);
        if (app->destroyRequested)
            break;
        timeout = 0;
    }
}
} // namespace vrs
extern "C" void android_main(android_app *app) {
    using namespace vrs;
    auto activity = app->activity;
    JNIEnv *env = nullptr;
    if (activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
        ANativeActivity_finish(activity);
        return;
    }
    try {
        while (!app->destroyRequested && (!app->window || app->activityState != APP_CMD_RESUME))
            pump(app, -1);
        if (!app->destroyRequested) {
            std::string dir =
                activity->externalDataPath ? activity->externalDataPath : activity->internalDataPath;
            mkdir(dir.c_str(), 0700);
            Quest quest(dir);
            quest.init(activity);
            while (!app->destroyRequested && !quest.exit) {
                pump(app, quest.running ? 0 : 20);
                if (app->destroyRequested)
                    break;
                quest.events();
                if (quest.running && !quest.exit)
                    quest.frame();
            }
        }
    } catch (const std::exception &e) {
        __android_log_print(ANDROID_LOG_ERROR, "VrSculpting", "%s", e.what());
    }
    if (!app->destroyRequested) {
        ANativeActivity_finish(activity);
        while (!app->destroyRequested)
            pump(app, -1);
    }
    activity->vm->DetachCurrentThread();
}
