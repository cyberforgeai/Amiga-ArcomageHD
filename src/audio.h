#ifndef ARCO_AUDIO_H
#define ARCO_AUDIO_H
int audio_init(void);
void audio_play(const char *);
void audio_close(void);
int audio_wait(void);
int audio_loaded(void);
int audio_lanes(void);
#endif
