/**
 * Looking Glass
 * Copyright © 2017-2022 The Looking Glass Authors
 * https://looking-glass.io
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc., 59
 * Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "interface/renderer.h"

#include "common/debug.h"
#include "common/KVMFR.h"
#include "common/option.h"
#include "common/sysinfo.h"
#include "common/rects.h"
#include "common/time.h"
#include "common/locking.h"
#include "app.h"
#include "util.h"

#include <math.h>
#include <string.h>

#include <vulkan/vulkan.h>

struct Options
{
};

struct Inst
{
  LG_Renderer base;
};

static struct Option vk_options[] =
{
  {0}
};

static const char * vk_getName(void)
{
  return "Vulkan";
}

static void vk_setup(void)
{
}

static bool vk_create(LG_Renderer ** renderer, const LG_RendererParams params,
    bool * needsOpenGL)
{
  struct Inst * this = calloc(1, sizeof(*this));
  if (!this)
  {
    DEBUG_INFO("Failed to allocate %lu bytes", sizeof(*this));
    return false;
  }

  *renderer = &this->base;
  *needsOpenGL = false;

	return true;
}

static bool vk_initialize(LG_Renderer * renderer)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
  return true;
}

static void vk_deinitialize(LG_Renderer * renderer)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
}

static bool vk_supports(LG_Renderer * renderer, LG_RendererSupport flag)
{
  struct Inst * this = UPCAST(struct Inst, renderer);

  switch(flag)
  {
    case LG_SUPPORTS_DMABUF:
      return false;  // TODO(tbrindus)

    default:
      return false;
  }
}

static void vk_onRestart(LG_Renderer * renderer)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
}

static void vk_calc_mouse_size(struct Inst * this)
{
}

static void vk_calc_mouse_state(struct Inst * this)
{
}

static void vk_update_scale_type(struct Inst * this)
{
}

static void vk_onResize(LG_Renderer * renderer, const int width, const int height, const double scale,
    const LG_RendererRect destRect, LG_RendererRotate rotate)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
}

static bool vk_onMouseShape(LG_Renderer * renderer, const LG_RendererCursor cursor,
    const int width, const int height,
    const int pitch, const uint8_t * data)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
  return true;
}

static bool vk_onMouseEvent(LG_Renderer * renderer, const bool visible,
    int x, int y, const int hx, const int hy)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
  return true;
}

static bool vk_onFrameFormat(LG_Renderer * renderer, const LG_RendererFormat format)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
  return true;
}

static bool vk_onFrame(LG_Renderer * renderer, const FrameBuffer * frame, int dmaFd,
    const FrameDamageRect * damageRects, int damageRectsCount)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
  return true;
}

static void vk_configUI(void * opaque, int * id)
{
}

static bool vk_renderStartup(LG_Renderer * renderer, bool useDMA)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
	VkInstance instance = VK_NULL_HANDLE;
	VkSurfaceKHR surface;

	app_vkInit(&instance, &surface);
  waylandShellAckConfigureIfNeeded();


  return true;
}

static bool vk_needsRender(LG_Renderer * renderer)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
  return true;
}

static bool vk_render(LG_Renderer * renderer, LG_RendererRotate rotate,
    const bool newFrame, const bool invalidateWindow,
    void (*preSwap)(void * udata), void * udata)
{
  struct Inst * this = UPCAST(struct Inst, renderer);
	DEBUG_WARN("ree");
  return true;
}

struct LG_RendererOps LGR_Vulkan =
{
  .getName       = vk_getName,
  .setup         = vk_setup,
  .create        = vk_create,
  .initialize    = vk_initialize,
  .deinitialize  = vk_deinitialize,
  .supports      = vk_supports,
  .onRestart     = vk_onRestart,
  .onResize      = vk_onResize,
  .onMouseShape  = vk_onMouseShape,
  .onMouseEvent  = vk_onMouseEvent,
  .onFrameFormat = vk_onFrameFormat,
  .onFrame       = vk_onFrame,
  .renderStartup = vk_renderStartup,
  .needsRender   = vk_needsRender,
  .render        = vk_render
};
