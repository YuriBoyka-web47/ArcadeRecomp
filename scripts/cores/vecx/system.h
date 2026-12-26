/* SPDX-License-Identifier: GPL-3.0-only */
/* The Vectrex's own system program, with the game Mine Storm in it, may be copied by everybody but not sold. So it is
   not built in here: it is the player's file, vectrex.bin in the system folder, read when a game starts.
   (8192 bytes; the usual one has the CRC-32 ba13fb57.) */
#ifndef VECX_BIOS_SYSTEM_H
#define VECX_BIOS_SYSTEM_H
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif

static unsigned char bios_data[8192];
static const unsigned int bios_data_size = sizeof bios_data;

static int bios_read(retro_environment_t environment, retro_log_printf_t say)
{
   const char *folder = NULL;
   char name[2048];
   FILE *f = NULL;
   size_t n = 0;
   if (!environment(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &folder) || !folder) folder = ".";
   snprintf(name, sizeof name, "%s/vectrex.bin", folder);
#ifdef _WIN32
   {
      wchar_t wide[2048];
      if (MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 2048)) f = _wfopen(wide, L"rb");
   }
#else
   f = fopen(name, "rb");
#endif
   if (f) { n = fread(bios_data, 1, sizeof bios_data, f); fclose(f); }
   if (n == sizeof bios_data) return 1;
   if (say) say(RETRO_LOG_ERROR, "The Vectrex system program is missing: %s\n", name);
   return 0;
}
#endif
