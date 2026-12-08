#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

enum { WIDTH = 620, HEIGHT = 387, MAX_FRAMES = 300 };

static int fail(const char *what) {
  fprintf(stderr, "%s failed: %s\n", what, SDL_GetError());
  return EXIT_FAILURE;
}

int main(void) {
  SDL_Init(SDL_INIT_VIDEO) orelse return fail("SDL_Init");
  defer SDL_Quit();

  SDL_Window *window = SDL_CreateWindow("Hello World!", WIDTH, HEIGHT, 0)
      orelse return fail("SDL_CreateWindow");
  defer SDL_DestroyWindow(window);

  SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL)
      orelse return fail("SDL_CreateRenderer");
  defer SDL_DestroyRenderer(renderer);

  SDL_IOStream *file = SDL_IOFromFile("img/grumpy-cat.bmp", "rb")
      orelse return fail("SDL_IOFromFile");
  SDL_Surface *bmp = SDL_LoadBMP_IO(file, true)
      orelse return fail("SDL_LoadBMP_IO");
  defer SDL_DestroySurface(bmp);

  SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, bmp)
      orelse return fail("SDL_CreateTextureFromSurface");
  defer SDL_DestroyTexture(tex);

  puts("Starting main loop...");
  int frames = 0;
  for (bool running = true; running;) {
    SDL_Event event;
    while (SDL_PollEvent(&event))
      if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_KEY_DOWN)
        running = false;

    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, tex, NULL, NULL);
    SDL_RenderPresent(renderer);
    SDL_Delay(16);

    if (++frames % 60 == 0)
      printf("Frame: %d\n", frames);
    if (frames >= MAX_FRAMES) {
      puts("Max frames reached");
      running = false;
    }
  }
  printf("Exited after %d frames\n", frames);
  return EXIT_SUCCESS;
}
