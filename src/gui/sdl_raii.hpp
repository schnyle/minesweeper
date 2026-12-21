#pragma once

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <concepts>
#include <memory>
#include <stdexcept>

class SdlSubSystem
{
public:
  explicit SdlSubSystem(SDL_InitFlags flags) : flags_(flags)
  {
    if (!SDL_InitSubSystem(flags_))
    {
      throw std::runtime_error(SDL_GetError());
    }
  }

  ~SdlSubSystem() { SDL_QuitSubSystem(flags_); }

  SdlSubSystem(const SdlSubSystem &) = delete;
  SdlSubSystem &operator=(const SdlSubSystem &) = delete;
  SdlSubSystem(SdlSubSystem &&) = delete;
  SdlSubSystem &operator=(SdlSubSystem &&) = delete;

private:
  SDL_InitFlags flags_;
};

template <auto DestroyFn> struct SdlDeleter
{
  void operator()(auto *p) const { DestroyFn(p); }
};

using WindowPtr = std::unique_ptr<SDL_Window, SdlDeleter<SDL_DestroyWindow>>;
using RendererPtr = std::unique_ptr<SDL_Renderer, SdlDeleter<SDL_DestroyRenderer>>;
using TexturePtr = std::unique_ptr<SDL_Texture, SdlDeleter<SDL_DestroyTexture>>;
using SurfacePtr = std::unique_ptr<SDL_Surface, SdlDeleter<SDL_DestroySurface>>;

template <typename T>
concept SdlPtr = std::same_as<T, WindowPtr> || std::same_as<T, RendererPtr> || std::same_as<T, TexturePtr> ||
                 std::same_as<T, SurfacePtr>;

template <SdlPtr Ptr> [[nodiscard]] Ptr sdl_init(typename Ptr::pointer raw)
{
  if (raw == nullptr)
  {
    throw std::runtime_error(SDL_GetError());
  }
  return Ptr{raw};
}
