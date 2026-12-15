/**
 * \file video.c
 * \brief Headless UI video stuff
 *
 * \author Marco van den Heuvel <blackystardust68@yahoo.com>
 * \author Michael C. Martin <mcmartin@gmail.com>
 */

/* This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
 *  02111-1307  USA.
 *
 */

#include "vice.h"

#include <stdio.h>

#include "cmdline.h"
#include "machine.h"
#include "resources.h"
#include "videoarch.h"
#include "video.h"

#ifdef __EMSCRIPTEN__
/* Computeum web host (c64-emulation/vm/src/vice_web.c): the canvas is rendered to RGBA8888 here
   (palette entries as R,G,B,A bytes) and handed to the frontend, which blits it to the page. */
#include <stdlib.h>
#include <stdint.h>
#include "palette.h"
void vice_web_frame_ready(const uint8_t *rgba, unsigned int width, unsigned int height);

static uint8_t *web_fb;
static unsigned int web_w, web_h;

static void web_set_palette(video_canvas_t *canvas)
{
    struct palette_s *palette = canvas->palette;
    video_render_color_tables_t *tables;
    unsigned int i;

    if (!palette || !canvas->videoconfig) {
        return;
    }
    tables = &canvas->videoconfig->color_tables;
    for (i = 0; i < palette->num_entries; i++) {
        palette_entry_t c = palette->entries[i];
        video_render_setphysicalcolor(canvas->videoconfig, (int)i,
            (uint32_t)c.red | ((uint32_t)c.green << 8) | ((uint32_t)c.blue << 16) | (0xffU << 24), 32);
    }
    for (i = 0; i < 256; i++) {
        video_render_setrawrgb(tables, i, i, i << 8, i << 16);
    }
    video_render_setrawalpha(tables, 0xffU << 24);
    video_render_initraw(canvas->videoconfig);
}
#endif


/** \brief  Command line options related to generic video output
 */
static const cmdline_option_t cmdline_options[] =
{
    CMDLINE_LIST_END
};


/** \brief  Integer/boolean resources related to video output
 */
static const resource_int_t resources_int[] =
{
    RESOURCE_INT_LIST_END
};

/** \brief  Arch-sepcific function to check which chip is
 *          currently "active", or has the focus of the user.
 *
 * Note: this version always returns VIDEO_CHIP_VICII since the headless build
 * has no concept of a canvas or even an active window, and this function only
 * makes sense in a "headful" build.
 */
int video_arch_get_active_chip(void)
{
    return VIDEO_CHIP_VICII;
}

/** \brief  Arch-specific initialization for a video canvas
 *  \param[inout] canvas The canvas being initialized
 *  \sa video_canvas_create
 */
void video_arch_canvas_init(struct video_canvas_s *canvas)
{
    /* printf("%s\n", __func__); */
}


/** \brief  Initialize command line options for generic video resouces
 *
 * \return  0 on success, < 0 on failure
 */
int video_arch_cmdline_options_init(void)
{
    /* printf("%s\n", __func__); */

    if (machine_class != VICE_MACHINE_VSID) {
        return cmdline_register_options(cmdline_options);
    }
    return 0;
}


/** \brief  Initialize video-related resources
 *
 * \return  0 on success, < on failure
 */
int video_arch_resources_init(void)
{
    /* printf("%s\n", __func__); */

    if (machine_class != VICE_MACHINE_VSID) {
        return resources_register_int(resources_int);
    }
    return 0;
}

/** \brief Clean up any memory held by arch-specific video resources. */
void video_arch_resources_shutdown(void)
{
    /* printf("%s\n", __func__); */
}

/** \brief Query whether a canvas is resizable.
 *  \param canvas The canvas to query
 *  \return TRUE if the canvas can be resized.
 */
char video_canvas_can_resize(video_canvas_t *canvas)
{
    /* printf("%s\n", __func__); */
#ifdef __EMSCRIPTEN__
    return 1;   /* the canvas takes the emulated screen's size (video-viewport.c sets it) */
#endif

    return 0;
}

/** \brief Create a new video_canvas_s.
 *  \param[inout] canvas A freshly allocated canvas object.
 *  \param[in]    width  Pointer to a width value. May be NULL if canvas
 *                       size is not yet known.
 *  \param[in]    height Pointer to a height value. May be NULL if canvas
 *                       size is not yet known.
 *  \param        mapped Unused.
 *  \return The completely initialized canvas. The window that holds
 *          it will be visible in the UI at time of return.
 */
video_canvas_t *video_canvas_create(video_canvas_t *canvas,
                                    unsigned int *width, unsigned int *height,
                                    int mapped)
{
    /* printf("%s\n", __func__); */

    canvas->created = 1;

    return canvas;
}

/** \brief Free a previously created video canvas and all its
 *         components.
 *  \param[in] canvas The canvas to destroy.
 */
void video_canvas_destroy(struct video_canvas_s *canvas)
{
    /* printf("%s\n", __func__); */
}

/** \brief Update the display on a video canvas to reflect the machine
 *         state.
 * \param canvas The canvas to update.
 * \param xs     A parameter to forward to video_canvas_render()
 * \param ys     A parameter to forward to video_canvas_render()
 * \param xi     X coordinate of the leftmost pixel to update
 * \param yi     Y coordinate of the topmost pixel to update
 * \param w      Width of the rectangle to update
 * \param h      Height of the rectangle to update
 */
void video_canvas_refresh(struct video_canvas_s *canvas,
                          unsigned int xs, unsigned int ys,
                          unsigned int xi, unsigned int yi,
                          unsigned int w, unsigned int h)
{
    /* printf("%s\n", __func__); */
#ifdef __EMSCRIPTEN__
    unsigned int cw, ch;

    if (!canvas || !canvas->draw_buffer || !canvas->videoconfig) {
        return;
    }
    cw = canvas->draw_buffer->canvas_physical_width;
    ch = canvas->draw_buffer->canvas_physical_height;
    if (cw == 0 || ch == 0) {
        return;
    }
    if (cw != web_w || ch != web_h) {
        free(web_fb);
        web_fb = calloc((size_t)cw * ch, 4);
        web_w = web_fb ? cw : 0;
        web_h = web_fb ? ch : 0;
    }
    xi *= canvas->videoconfig->scalex;
    w *= canvas->videoconfig->scalex;
    yi *= canvas->videoconfig->scaley;
    h *= canvas->videoconfig->scaley;
    if (!web_fb || xi + w > web_w || yi + h > web_h) {
        return;
    }
    video_canvas_render(canvas, web_fb, (int)w, (int)h, (int)xs, (int)ys, (int)xi, (int)yi, (int)(web_w * 4));
    vice_web_frame_ready(web_fb, web_w, web_h);
#endif
}

/** \brief Update canvas size to match the draw buffer size requested
 *         by the emulation core.
 * \param canvas The video canvas to update.
 * \param resize_canvas Ignored - the canvas will always resize.
 */

void video_canvas_resize(struct video_canvas_s *canvas, char resize_canvas)
{
    /* printf("%s\n", __func__); */
#ifdef __EMSCRIPTEN__
    if (canvas) {
        web_set_palette(canvas);
    }
#endif
}

/** \brief Assign a palette to the canvas.
 * \param canvas The canvas to update the palette
 * \param palette The new palette to assign
 * \return Zero on success, nonzero on failure
 */
int video_canvas_set_palette(struct video_canvas_s *canvas,
                             struct palette_s *palette)
{
    /* printf("%s\n", __func__); */

    canvas->palette = palette;
#ifdef __EMSCRIPTEN__
    web_set_palette(canvas);
#endif

    return 0;
}

/** \brief Perform any frontend-specific initialization.
 *  \return 0 on success, nonzero on failure
 */
int video_init(void)
{
    /* printf("%s\n", __func__); */

    return 0;
}

/** \brief Perform any frontend-specific uninitialization. */
void video_shutdown(void)
{
    /* printf("%s\n", __func__); */
}
