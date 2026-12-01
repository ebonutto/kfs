#include "drivers/vga.h"

#include "lib/ctype.h"
#include "lib/string.h"

#define VGA_MEMORY ((volatile u16 *)0xB8000)

#define VGA_TAB_SIZE 4

static t_screen g_screens[NB_SCREENS];
static size_t   g_current_screen = 0;

/* Saved content of the screens that are not displayed */
static u16 g_backup[NB_SCREENS][VGA_SIZE];

/* Hardware level: VGA cell format and video memory */

static u16 vga_entry(char c, u8 color)
{
	return ((u16)(((u16)color << 8) | (u8)c));
}

static void vga_copy(volatile u16 *dest, volatile u16 *src, size_t n)
{
	for (size_t i = 0; i < n; i++)
		dest[i] = src[i];
}

static void vga_fill(volatile u16 *dest, u16 value, size_t n)
{
	for (size_t i = 0; i < n; i++)
		dest[i] = value;
}

/* Virtual screen level */

static void screen_set_color(t_screen *s, t_vga_color fg, t_vga_color bg)
{
	s->color = (u8)(fg | (bg << 4));
}

static u16 screen_blank(const t_screen *s)
{
	return (vga_entry(' ', s->color));
}

static size_t screen_index(const t_screen *s)
{
	return (s->row * VGA_WIDTH + s->col);
}

static void screen_clear(t_screen *s)
{
	vga_fill(s->buffer, screen_blank(s), VGA_SIZE);
	s->row = 0;
	s->col = 0;
}

static void screen_init(t_screen *s)
{
	screen_set_color(s, VGA_GREEN, VGA_BLACK);
	screen_clear(s);
}

void vga_init(void)
{
	memset(g_screens, 0, sizeof(g_screens));
	for (size_t i = 0; i < NB_SCREENS; i++) {
		g_screens[i].buffer = (i == 0) ? VGA_MEMORY : g_backup[i];
		screen_init(&g_screens[i]);
	}
	g_current_screen = 0;
}

static void screen_scroll(t_screen *s)
{
	vga_copy(s->buffer, s->buffer + VGA_WIDTH, VGA_SIZE - VGA_WIDTH);
	vga_fill(s->buffer + VGA_SIZE - VGA_WIDTH, screen_blank(s), VGA_WIDTH);
	s->row = VGA_HEIGHT - 1;
}

static void screen_newline(t_screen *s)
{
	s->col = 0;
	s->row++;
	if (s->row >= VGA_HEIGHT)
		screen_scroll(s);
}

static void screen_backspace(t_screen *s)
{
	if (s->col > 0)
		s->col--;
	else if (s->row > 0) {
		s->row--;
		s->col = VGA_WIDTH - 1;
	} else
		return ;
	s->buffer[screen_index(s)] = screen_blank(s);
}

static void screen_tab(t_screen *s)
{
	size_t n;

	n = VGA_TAB_SIZE - (s->col % VGA_TAB_SIZE);

	while (n--)
		screen_putchar(s, ' ');
}

void screen_putchar(t_screen *s, char c)
{
	if (c == '\n')
		screen_newline(s);
	else if (c == '\b')
		screen_backspace(s);
	else if (c == '\t')
		screen_tab(s);
	else if (isprint(c)) {
		s->buffer[screen_index(s)] = vga_entry(c, s->color);
		s->col++;
		if (s->col >= VGA_WIDTH)
			screen_newline(s);
	}
}

void screen_putstr(t_screen *s, const char *str)
{
	while (*str)
		screen_putchar(s, *str++);
}

t_screen *screen_current(void)
{
	return (&g_screens[g_current_screen]);
}

void screen_switch(size_t index)
{
	t_screen *from;
	t_screen *to;

	if (index >= NB_SCREENS || index == g_current_screen)
		return ;

	from = &g_screens[g_current_screen];
	to = &g_screens[index];

	vga_copy(g_backup[g_current_screen], VGA_MEMORY, VGA_SIZE);
	from->buffer = g_backup[g_current_screen];

	vga_copy(VGA_MEMORY, to->buffer, VGA_SIZE);
	to->buffer = VGA_MEMORY;

	g_current_screen = index;
}

void screen_prev(void)
{
	screen_switch((g_current_screen + NB_SCREENS - 1) % NB_SCREENS);
}

void screen_next(void)
{
	screen_switch((g_current_screen + 1) % NB_SCREENS);
}
