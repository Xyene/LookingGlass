/**
 * Looking Glass
 * Copyright © 2017-2021 The Looking Glass Authors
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

#include "filter.h"
#include "framebuffer.h"

#include "common/array.h"
#include "common/countedbuffer.h"
#include "common/debug.h"
#include "common/option.h"
#include "cimgui.h"
#include "ffx.h"

#include "basic.vert.h"
#include "anime4k_conv_pass_0.frag.h"
#include "anime4k_conv_pass_1.frag.h"
#include "anime4k_conv_pass_2.frag.h"
#include "anime4k_conv_pass_3.frag.h"
#include "anime4k_conv_pass_4.frag.h"
#include "anime4k_conv_pass_5.frag.h"
#include "anime4k_conv_pass_6.frag.h"
#include "anime4k_conv_pass_7.frag.h"
#include "anime4k_conv_pass_8.frag.h"
#include "anime4k_conv_pass_9.frag.h"

typedef struct EGL_FilterAnime4KDeblur
{
  EGL_Filter base;

  EGL_Shader    * conv_pass[10];
  bool            enable, active;
  CountedBuffer * consts;
  EGL_Uniform     pass_uniforms[10][10]; // TODO this is jagged

  enum EGL_PixelFormat pixFmt;
  unsigned int width, height;
  unsigned int inWidth, inHeight;
  bool sizeChanged;
  bool prepared;

  EGL_Framebuffer * luman0Fb, * luman1Fb, * luman2Fb, * luman3Fb, * luman4Fb,
									* luman5Fb, * mmKernelFb;
  GLuint            sampler[5];
}
EGL_FilterAnime4KDeblur;

static void egl_filterAnime4KDeblurEarlyInit(void)
{
}

static bool egl_filterAnime4KDeblurInit(EGL_Filter ** filter)
{
  EGL_FilterAnime4KDeblur * this = calloc(1, sizeof(*this));
  if (!this)
  {
    DEBUG_ERROR("Failed to allocate ram");
    return false;
  }

	for (int i = 0; i < 10; i++)
		if (!egl_shaderInit(&this->conv_pass[i]))
		{
			DEBUG_ERROR("Failed to initialize the pass %d shader", i);
			goto error_this;
		}

  if (!egl_shaderCompile(this->conv_pass[0],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_0_frag, b_shader_anime4k_conv_pass_0_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 0 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[1],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_1_frag, b_shader_anime4k_conv_pass_1_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 1 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[2],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_2_frag, b_shader_anime4k_conv_pass_2_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 2 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[3],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_3_frag, b_shader_anime4k_conv_pass_3_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 3 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[4],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_4_frag, b_shader_anime4k_conv_pass_4_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 4 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[5],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_5_frag, b_shader_anime4k_conv_pass_5_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 5 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[6],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_6_frag, b_shader_anime4k_conv_pass_6_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 6 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[7],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_7_frag, b_shader_anime4k_conv_pass_7_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 7 shader");
    goto error_rcas;
  }

  if (!egl_shaderCompile(this->conv_pass[8],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_8_frag, b_shader_anime4k_conv_pass_8_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 8 shader");
    goto error_rcas;
  }

	if (!egl_shaderCompile(this->conv_pass[9],
        b_shader_basic_vert        , b_shader_basic_vert_size,
        b_shader_anime4k_conv_pass_9_frag, b_shader_anime4k_conv_pass_9_frag_size)
     )
  {
    DEBUG_ERROR("Failed to compile the pass 9 shader");
    goto error_rcas;
  }

  this->consts = countedBufferNew(16 * sizeof(GLuint));
  if (!this->consts)
  {
    DEBUG_ERROR("Failed to allocate consts buffer");
    goto error_rcas;
  }

//  this->enable = true;

	{
	EGL_Uniform * u = this->pass_uniforms[0];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[0], "native");
	u[0].i[0] = 0;
	}

	{
	EGL_Uniform * u = this->pass_uniforms[1];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[1], "luman0");
	u[0].i[0] = 0;
	}
	{
	EGL_Uniform * u = this->pass_uniforms[2];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[2], "luman1");
	u[0].i[0] = 0;
	}
	{
	EGL_Uniform * u = this->pass_uniforms[3];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[3], "luman2");
	u[0].i[0] = 0;
	}
	{
	EGL_Uniform * u = this->pass_uniforms[4];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[4], "luman3");
	u[0].i[0] = 0;
	}
	{
	EGL_Uniform * u = this->pass_uniforms[5];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[5], "luman4");
	u[0].i[0] = 0;
	}
	{
	EGL_Uniform * u = this->pass_uniforms[6];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[6], "luman1");
	u[0].i[0] = 0;
  u[1].type = EGL_UNIFORM_TYPE_1I;
  u[1].location = egl_shaderGetUniform(this->conv_pass[6], "luman2");
	u[1].i[0] = 1;
  u[2].type = EGL_UNIFORM_TYPE_1I;
  u[2].location = egl_shaderGetUniform(this->conv_pass[6], "luman3");
	u[2].i[0] = 2;
  u[3].type = EGL_UNIFORM_TYPE_1I;
  u[3].location = egl_shaderGetUniform(this->conv_pass[6], "luman4");
	u[3].i[0] = 3;
  u[4].type = EGL_UNIFORM_TYPE_1I;
  u[4].location = egl_shaderGetUniform(this->conv_pass[6], "luman5");
	u[4].i[0] = 4;
	DEBUG_WARN("aaaa %d %d", u[1].i[0], u[2].i[0]);
	}
	{
	EGL_Uniform * u = this->pass_uniforms[7];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[7], "native");
	u[0].i[0] = 0;
	}
	{
	EGL_Uniform * u = this->pass_uniforms[8];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[8], "mmKernel");
	u[0].i[0] = 0;
	}
	{
	EGL_Uniform * u = this->pass_uniforms[9];
  u[0].type = EGL_UNIFORM_TYPE_1I;
  u[0].location = egl_shaderGetUniform(this->conv_pass[9], "native");
	u[0].i[0] = 0;
  u[1].type = EGL_UNIFORM_TYPE_1I;
  u[1].location = egl_shaderGetUniform(this->conv_pass[9], "mmKernel");
	u[1].i[0] = 1;
  u[2].type = EGL_UNIFORM_TYPE_1I;
  u[2].location = egl_shaderGetUniform(this->conv_pass[9], "luman0");
	u[2].i[0] = 2;
	}

	// TODO: error check
	egl_framebufferInit(&this->luman0Fb);
	egl_framebufferInit(&this->luman1Fb);
	egl_framebufferInit(&this->luman2Fb);
	egl_framebufferInit(&this->luman3Fb);
	egl_framebufferInit(&this->luman4Fb);
	egl_framebufferInit(&this->luman5Fb);
	egl_framebufferInit(&this->mmKernelFb);

  glGenSamplers(5, this->sampler);
	for (int i = 0; i < 5; i++) {
		glSamplerParameteri(this->sampler[i], GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glSamplerParameteri(this->sampler[i], GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glSamplerParameteri(this->sampler[i], GL_TEXTURE_WRAP_S    , GL_CLAMP_TO_EDGE);
		glSamplerParameteri(this->sampler[i], GL_TEXTURE_WRAP_T    , GL_CLAMP_TO_EDGE);
	}

  *filter = &this->base;
  return true;

error_rcas:
  // TODO egl_shaderFree(&this->rcas);

error_this:
  free(this);
  return false;
}

static void egl_filterAnime4KDeblurFree(EGL_Filter * filter)
{
  EGL_FilterAnime4KDeblur * this = UPCAST(EGL_FilterAnime4KDeblur, filter);

// TODO  egl_shaderFree(&this->easu);
//  egl_shaderFree(&this->rcas);
  countedBufferRelease(&this->consts);
  // TODO: free fbs
  glDeleteSamplers(5, this->sampler);
  free(this);
}

static bool egl_filterAnime4KDeblurImguiConfig(EGL_Filter * filter)
{
  EGL_FilterAnime4KDeblur * this = UPCAST(EGL_FilterAnime4KDeblur, filter);

  bool  redraw    = false;
  bool  enable    = this->enable;

  igCheckbox("Enabled", &enable);
  if (enable != this->enable)
  {
    this->enable = enable;
    redraw = true;
  }

  if (redraw)
    this->prepared = false;

  return redraw;
}

static void egl_filterAnime4KDeblurSetOutputResHint(EGL_Filter * filter,
    unsigned int width, unsigned int height)
{
  EGL_FilterAnime4KDeblur * this = UPCAST(EGL_FilterAnime4KDeblur, filter);
  if (this->width == width && this->height == height)
    return;

  this->width       = width;
  this->height      = height;
  this->sizeChanged = true;
  this->prepared    = false;
}

static bool egl_filterAnime4KDeblurSetup(EGL_Filter * filter,
    enum EGL_PixelFormat pixFmt, unsigned int width, unsigned int height)
{
  EGL_FilterAnime4KDeblur * this = UPCAST(EGL_FilterAnime4KDeblur, filter);

  if (pixFmt == this->pixFmt && !this->sizeChanged &&
      width == this->inWidth && height == this->inHeight)
    return true;

	DEBUG_WARN("input %dx%d to %dx%d", width, height, this->width, this->height);
	// TODO: error check
	egl_framebufferSetup(this->luman0Fb, pixFmt, width, height);
	egl_framebufferSetup(this->luman1Fb, pixFmt, width, height);
	egl_framebufferSetup(this->luman2Fb, pixFmt, width, height);
	egl_framebufferSetup(this->luman3Fb, pixFmt, width, height);
	egl_framebufferSetup(this->luman4Fb, pixFmt, width, height);
	egl_framebufferSetup(this->luman5Fb, pixFmt, width, height);
	egl_framebufferSetup(this->mmKernelFb, pixFmt, width, height);

  this->inWidth     = width;
  this->inHeight    = height;
  this->active      = this->width > width && this->height > height;
	this->active      = true;
  this->sizeChanged = false;
  this->pixFmt      = pixFmt;
  this->prepared    = false;

  return true;
}

static void egl_filterAnime4KDeblurGetOutputRes(EGL_Filter * filter,
    unsigned int *width, unsigned int *height)
{
  EGL_FilterAnime4KDeblur * this = UPCAST(EGL_FilterAnime4KDeblur, filter);
  *width  = this->width;
  *height = this->height;
}

static bool egl_filterAnime4KDeblurPrepare(EGL_Filter * filter)
{
  EGL_FilterAnime4KDeblur * this = UPCAST(EGL_FilterAnime4KDeblur, filter);

  if (!this->enable || !this->active)
    return false;

  if (this->prepared)
    return true;

  egl_shaderSetUniforms(this->conv_pass[0], this->pass_uniforms[0], 1);
  egl_shaderSetUniforms(this->conv_pass[1], this->pass_uniforms[1], 1);
  egl_shaderSetUniforms(this->conv_pass[2], this->pass_uniforms[2], 1);
  egl_shaderSetUniforms(this->conv_pass[3], this->pass_uniforms[3], 1);
  egl_shaderSetUniforms(this->conv_pass[4], this->pass_uniforms[4], 1);
  egl_shaderSetUniforms(this->conv_pass[5], this->pass_uniforms[5], 1);
  egl_shaderSetUniforms(this->conv_pass[6], this->pass_uniforms[6], 5);
  egl_shaderSetUniforms(this->conv_pass[7], this->pass_uniforms[7], 1);
  egl_shaderSetUniforms(this->conv_pass[8], this->pass_uniforms[8], 1);
  egl_shaderSetUniforms(this->conv_pass[9], this->pass_uniforms[9], 3);

	this->prepared = true;

  return true;
}

static GLuint egl_filterAnime4KDeblurRun(EGL_Filter * filter, EGL_Model * model,
    GLuint texture)
{
  EGL_FilterAnime4KDeblur * this = UPCAST(EGL_FilterAnime4KDeblur, filter);

	// Anime4K-v3.1-Deblur-CNN(M)-Conv-4x3x3x1
  egl_framebufferBind(this->luman0Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[0]);
  egl_modelRender(model);
	GLuint luman0 = egl_framebufferGetTexture(this->luman0Fb);

  // Anime4K-v3.1-Deblur-CNN(M)-Conv-4x3x3x8
  egl_framebufferBind(this->luman1Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, luman0);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[1]);
  egl_modelRender(model);
	GLuint luman1 = egl_framebufferGetTexture(this->luman1Fb);

	// Anime4K-v3.1-Deblur-CNN(M)-Conv-4x3x3x8
  egl_framebufferBind(this->luman2Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, luman1);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[2]);
  egl_modelRender(model);
	GLuint luman2 = egl_framebufferGetTexture(this->luman2Fb);

	// Anime4K-v3.1-Deblur-CNN(M)-Conv-4x3x3x8
  egl_framebufferBind(this->luman3Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, luman2);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[3]);
  egl_modelRender(model);
	GLuint luman3 = egl_framebufferGetTexture(this->luman3Fb);

	// Anime4K-v3.1-Deblur-CNN(M)-Conv-4x3x3x8
  egl_framebufferBind(this->luman4Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, luman3);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[4]);
  egl_modelRender(model);
	GLuint luman4 = egl_framebufferGetTexture(this->luman4Fb);

	// Anime4K-v3.1-Deblur-CNN(M)-Conv-4x3x3x8
  egl_framebufferBind(this->luman5Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, luman4);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[5]);
  egl_modelRender(model);
	GLuint luman5 = egl_framebufferGetTexture(this->luman5Fb);

	// Anime4K-v3.1-Deblur-CNN(M)-Conv-Reduce
  egl_framebufferBind(this->luman0Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, luman1);
  glBindSampler(0, this->sampler[0]);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, luman2);
  glBindSampler(1, this->sampler[1]);
  glActiveTexture(GL_TEXTURE2);
  glBindTexture(GL_TEXTURE_2D, luman3);
  glBindSampler(2, this->sampler[2]);
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_2D, luman4);
  glBindSampler(3, this->sampler[3]);
  glActiveTexture(GL_TEXTURE4);
  glBindTexture(GL_TEXTURE_2D, luman5);
  glBindSampler(4, this->sampler[4]);
  egl_shaderUse(this->conv_pass[6]);
  egl_modelRender(model);

	if(true) return luman0;

  // Anime4K-v3.1-Deblur-CNN(M)-Kernel(X)
	// TODO components=2?
  egl_framebufferBind(this->mmKernelFb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[7]);
  egl_modelRender(model);
	GLuint mmKernel = egl_framebufferGetTexture(this->mmKernelFb);

  // Anime4K-v3.1-Deblur-CNN(M)-Kernel(Y)
  egl_framebufferBind(this->mmKernelFb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, mmKernel);
  glBindSampler(0, this->sampler[0]);
  egl_shaderUse(this->conv_pass[8]);
  egl_modelRender(model);

	// Anime4K-v3.1-Deblur-CNN(M)
	// TODO luman1 is a hack
  egl_framebufferBind(this->luman1Fb);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture);
  glBindSampler(0, this->sampler[0]);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, mmKernel);
  glBindSampler(1, this->sampler[1]);
  glActiveTexture(GL_TEXTURE2);
  glBindTexture(GL_TEXTURE_2D, luman0);
  glBindSampler(2, this->sampler[2]);
  egl_shaderUse(this->conv_pass[9]);
  egl_modelRender(model);

	return luman1;
}

EGL_FilterOps egl_filterAnime4KDeblurOps =
{
  .name             = "Anime4K Deblur",
  .type             = EGL_FILTER_TYPE_UPSCALE,
  .earlyInit        = egl_filterAnime4KDeblurEarlyInit,
  .init             = egl_filterAnime4KDeblurInit,
  .free             = egl_filterAnime4KDeblurFree,
  .imguiConfig      = egl_filterAnime4KDeblurImguiConfig,
  .setup            = egl_filterAnime4KDeblurSetup,
  .setOutputResHint = egl_filterAnime4KDeblurSetOutputResHint,
  .getOutputRes     = egl_filterAnime4KDeblurGetOutputRes,
  .prepare          = egl_filterAnime4KDeblurPrepare,
  .run              = egl_filterAnime4KDeblurRun
};
