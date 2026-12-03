#include "Engine.h"
#include "Core/File.h"
#include "Resources/ResourceManager.h"

#define MAX_LIGHTS 8
//#define RTT
#define POST_PROCESS

using namespace nu;

int main() {
    // SET DIRECTORY
    SetWorkingDirectory("Assets");

    Engine::Get().Initialize();

    auto colorTexture = std::make_shared<Texture>();
    colorTexture->Create(
		Engine::Get().GetRenderer().GetWidth(), Engine::Get().GetRenderer().GetHeight(),
		SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
		SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
		Engine::Get().GetRenderer()
	);

	Resources().AddResource("render_texture", colorTexture);

    auto depthTexture = std::make_shared<Texture>();
    depthTexture->Create(
        Engine::Get().GetRenderer().GetWidth(),
        Engine::Get().GetRenderer().GetHeight(),
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
		Engine::Get().GetRenderer()
    );

	Scene scene;
	scene.Load("scenes/scene_skybox.json");

    // MAIN LOOP
    bool quit = false;
    while (!quit) {

        // UPDATE
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            Engine::Get().GetEditor().ProcessEvent(event);

            if (event.type == SDL_EVENT_QUIT) {
                quit = true;
            }

            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE) {
                quit = true;
            }
        }

        // ENGINE UPDATE (audio, input, time)
        Engine::Get().Update();
		float time = Engine::Get().GetTime().GetTime();
		float dt = Engine::Get().GetTime().GetDeltaTime();

        scene.Update(dt);
        Engine::Get().GetEditor().BeginFrame();
        Engine::Get().GetEditor().Update(scene);
        
#ifdef RTT
        if (Engine::Get().GetRenderer().BeginFrame()) {
            //render to texture
            scene.GetActorByName("CameraA")->SetActive(false);
            scene.GetActorByName("CameraB")->SetActive(true);
            scene.GetActorByName("Cube")->SetActive(false);

            Engine::Get().GetRenderer().BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(Engine::Get().GetRenderer());
            Engine::Get().GetRenderer().EndRenderPass();

            //render to screen
            scene.GetActorByName("CameraA")->SetActive(true);
            scene.GetActorByName("CameraB")->SetActive(false);
            scene.GetActorByName("Cube")->SetActive(true);


            Engine::Get().GetRenderer().BeginRenderPass();
            scene.Draw(Engine::Get().GetRenderer());
            Engine::Get().GetRenderer().EndRenderPass();

            Engine::Get().GetEditor().Draw(Engine::Get().GetRenderer());
            Engine::Get().GetRenderer().EndFrame();
        }

#elif defined(POST_PROCESS)

        if (Engine::Get().GetRenderer().BeginFrame()) {
            //render to texture

            Engine::Get().GetRenderer().BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(Engine::Get().GetRenderer());
            Engine::Get().GetRenderer().EndRenderPass();

            //render to screen

            Engine::Get().GetRenderer().BeginRenderPass();
            scene.GetActorByName("PostProcess")->Draw(Engine::Get().GetRenderer());

            Engine::Get().GetRenderer().EndRenderPass();

            Engine::Get().GetEditor().Draw(Engine::Get().GetRenderer());
            Engine::Get().GetRenderer().EndFrame();
        }
#else
        if (Engine::Get().GetRenderer().BeginFrame()) {
            Engine::Get().GetRenderer().BeginRenderPass();

            scene.Draw(Engine::Get().GetRenderer());
            Engine::Get().GetRenderer().EndRenderPass();
            Engine::Get().GetEditor().Draw(Engine::Get().GetRenderer());

            Engine::Get().GetRenderer().EndFrame();
        }
#endif
    }

    // SHUTDOWN
    Engine::Get().Shutdown();

    return 0;
}