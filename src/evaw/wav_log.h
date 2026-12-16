/* libwav - WAV file interpreter
 * Copyright (C) 2016 Vincent Torri
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#ifndef WAV_LOG_H
#define WAV_LOG_H

#include <stdarg.h>

#define WAV_LOG(l, ...) \
    wav_log_print(l, __FILE__, __func__, __LINE__, __VA_ARGS__)

#define WAV_LOG_ERR(...) \
    WAV_LOG(WAV_LOG_LEVEL_ERR, __VA_ARGS__)

#define WAV_LOG_WARN(...) \
    WAV_LOG(WAV_LOG_LEVEL_WARN, __VA_ARGS__)

#define WAV_LOG_INFO(...) \
    WAV_LOG(WAV_LOG_LEVEL_INFO, __VA_ARGS__)

#define WAV_LOG_DBG(...) \
    WAV_LOG(WAV_LOG_LEVEL_DBG, __VA_ARGS__)

typedef enum
{
    WAV_LOG_LEVEL_ERR,
    WAV_LOG_LEVEL_WARN,
    WAV_LOG_LEVEL_INFO,
    WAV_LOG_LEVEL_DBG,
    WAV_LOG_LEVEL_LAST
} Wav_Log_Level;


typedef void (*Wav_Log_Print_Cb)(Wav_Log_Level level,
				 const char *file,
				 const char *fct,
				 int line,
				 const char *fmt,
				 void *data,
				 va_list args);

void wav_log_init(void);

void wav_log_print_cb_set(Wav_Log_Print_Cb cb, void *data);

void wav_log_print_cb_stderr(Wav_Log_Level level,
                                     const char *file,
                                     const char *fct,
                                     int line,
                                     const char *fmt,
                                     void *data,
                                     va_list args);

void wav_log_print_cb_stdout(Wav_Log_Level level,
                                     const char *file,
                                     const char *fct,
                                     int line,
                                     const char *fmt,
                                     void *data,
                                     va_list args);

void wav_log_print(Wav_Log_Level level,
                           const char *file,
                           const char *fct,
                           int line,
                           const char *fmt, ...);

void wav_log_level_set(Wav_Log_Level level);

Wav_Log_Level wav_log_level_get(void);

#endif /* WAV_LOG_H */
