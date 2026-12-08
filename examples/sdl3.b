#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

const WIDTH = 620;
const HEIGHT = 387;
const MAX_FRAMES = 300;

static int fail(cstr what) {
  fprintf(stderr, "%s failed: %s\n", what, SDL_GetError());
  return EXIT_FAILURE;
}

int main(void) {
  SDL_Init(SDL_INIT_VIDEO) or return fail("SDL_Init");
  defer SDL_Quit();

  SDL_Window *window = SDL_CreateWindow("Hello World!", WIDTH, HEIGHT, 0) or
      return fail("SDL_CreateWindow");
  defer SDL_DestroyWindow(window);

  SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL) or
      return fail("SDL_CreateRenderer");
  defer SDL_DestroyRenderer(renderer);

  SDL_IOStream *file = SDL_IOFromFile("img/grumpy-cat.bmp", "rb") or
      return fail("SDL_IOFromFile");
  SDL_Surface *bmp = SDL_LoadBMP_IO(file, true) or
      return fail("SDL_LoadBMP_IO");
  defer SDL_DestroySurface(bmp);

  SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, bmp) or
      return fail("SDL_CreateTextureFromSurface");
  defer SDL_DestroyTexture(tex);

  println("Starting main loop...");
  int frames = 0;
  for (bool running = true; running;) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_KEY_DOWN) {
        running = false;
      }
    }

    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, tex, NULL, NULL);
    SDL_RenderPresent(renderer);
    SDL_Delay(16);

    if (++frames % 60 == 0) {
      println("Frame: {{frames}}");
    }
    if (frames >= MAX_FRAMES) {
      println("Max frames reached");
      running = false;
    }
  }
  println("Exited after {{frames}} frames");
  return EXIT_SUCCESS;
}
