#ifndef CSYNTH_PLAYER_RUN_H
#define CSYNTH_PLAYER_RUN_H

#include "../io/player.h"
#include "./run.h"

typedef struct
{
    Player player;
    size_t sample_rate;
    size_t start;
    double gain;
    size_t count;
    Func **channels;
} PlayerRun;

csError player_run_init(void *context)
{
    PlayerRun *run = (PlayerRun *)context;
    return player_open_callback(&run->player, run->sample_rate, run->gain, run->start, run->count, run->channels, NULL, NULL);
}

void player_run_free(void *context)
{
    PlayerRun *run = (PlayerRun *)context;
    player_close(&run->player);
}

RunLoop player_run_channels(size_t count, Func **channels)
{
    PlayerRun *run = (PlayerRun *)malloc_(sizeof(PlayerRun));
    if (run != NULL)
    {
        run->sample_rate = SAMPLE_RATE;
        run->gain = PLAYER_GAIN;
        run->start = 0;
        run->count = count;
        run->channels = channels;
    }
    return (RunLoop){
        .init = player_run_init,
        .free = player_run_free,
        .context = run,
        .manage_context = true,
    };
}

#define player_run(...) player_run_channels(ARGS_FUNC(__VA_ARGS__))

#endif // CSYNTH_PLAYER_RUN_H
