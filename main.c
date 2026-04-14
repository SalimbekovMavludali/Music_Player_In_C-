#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/stat.h>
#include <dirent.h>

#define MAX_SONGS 100
#define MAX_PATH_LENGTH 256
#define MAX_TITLE_LENGTH 128

// Song structure
typedef struct {
    char title[MAX_TITLE_LENGTH];
    char artist[MAX_TITLE_LENGTH];
    char filepath[MAX_PATH_LENGTH];
    int duration; // in seconds
} Song;

// Player state
typedef struct {
    Song playlist[MAX_SONGS];
    int song_count;
    int current_song_index;
    int is_playing;
    int is_paused;
    pthread_t play_thread;
    int stop_flag;
} MusicPlayer;

// Global player instance
MusicPlayer player;

// Function prototypes
void init_player(MusicPlayer *player);
int load_songs_from_directory(MusicPlayer *player, const char *directory);
void display_playlist(MusicPlayer *player);
void play_song(MusicPlayer *player, int index);
void pause_song(MusicPlayer *player);
void resume_song(MusicPlayer *player);
void stop_song(MusicPlayer *player);
void next_song(MusicPlayer *player);
void previous_song(MusicPlayer *player);
void* playback_thread(void *arg);
void print_help();
void clear_screen();
char* get_filename_from_path(const char *path);

// Initialize the player
void init_player(MusicPlayer *player) {
    player->song_count = 0;
    player->current_song_index = -1;
    player->is_playing = 0;
    player->is_paused = 0;
    player->stop_flag = 0;
}

// Extract filename from path
char* get_filename_from_path(const char *path) {
    const char *filename = strrchr(path, '/');
    return (filename) ? (char*)(filename + 1) : (char*)path;
}

// Load songs from directory (looks for .mp3, .wav, .ogg files)
int load_songs_from_directory(MusicPlayer *player, const char *directory) {
    DIR *dir;
    struct dirent *entry;
    struct stat file_stat;
    
    dir = opendir(directory);
    if (dir == NULL) {
        printf("Error: Cannot open directory '%s'\n", directory);
        return -1;
    }
    
    while ((entry = readdir(dir)) != NULL && player->song_count < MAX_SONGS) {
        // Skip hidden files and directories
        if (entry->d_name[0] == '.') continue;
        
        char filepath[MAX_PATH_LENGTH];
        snprintf(filepath, sizeof(filepath), "%s/%s", directory, entry->d_name);
        
        // Check if it's a regular file
        if (stat(filepath, &file_stat) == 0 && S_ISREG(file_stat.st_mode)) {
            // Check for audio file extensions
            char *ext = strrchr(entry->d_name, '.');
            if (ext && (strcasecmp(ext, ".mp3") == 0 || 
                       strcasecmp(ext, ".wav") == 0 || 
                       strcasecmp(ext, ".ogg") == 0)) {
                
                // Copy song info
                strncpy(player->playlist[player->song_count].filepath, filepath, MAX_PATH_LENGTH - 1);
                player->playlist[player->song_count].filepath[MAX_PATH_LENGTH - 1] = '\0';
                
                // Use filename as title (without extension)
                char *title = strdup(get_filename_from_path(filepath));
                char *dot = strrchr(title, '.');
                if (dot) *dot = '\0';
                strncpy(player->playlist[player->song_count].title, title, MAX_TITLE_LENGTH - 1);
                player->playlist[player->song_count].title[MAX_TITLE_LENGTH - 1] = '\0';
                free(title);
                
                // Set default artist
                strcpy(player->playlist[player->song_count].artist, "Unknown Artist");
                
                // Default duration (in real app, this would be read from file metadata)
                player->playlist[player->song_count].duration = 180;
                
                player->song_count++;
            }
        }
    }
    
    closedir(dir);
    return player->song_count;
}

// Display the playlist
void display_playlist(MusicPlayer *player) {
    printf("\n=== Playlist (%d songs) ===\n", player->song_count);
    for (int i = 0; i < player->song_count; i++) {
        char marker = (i == player->current_song_index) ? '>' : ' ';
        printf("%c [%d] %s - %s\n", marker, i + 1, 
               player->playlist[i].title, 
               player->playlist[i].artist);
    }
    printf("========================\n");
}

// Simulate song playback (in real app, integrate with audio library like libmad, portaudio, etc.)
void* playback_thread(void *arg) {
    MusicPlayer *player = (MusicPlayer*)arg;
    
    while (!player->stop_flag) {
        if (player->is_playing && !player->is_paused && player->current_song_index >= 0) {
            Song *current = &player->playlist[player->current_song_index];
            printf("\n♪ Now Playing: %s - %s\n", current->title, current->artist);
            
            // Simulate playback progress
            for (int sec = 0; sec < current->duration && !player->stop_flag; sec++) {
                if (player->is_paused) {
                    // Wait while paused
                    while (player->is_paused && !player->stop_flag) {
                        usleep(100000);
                    }
                    if (player->stop_flag) break;
                }
                
                // Display progress
                int mins = sec / 60;
                int secs = sec % 60;
                printf("\rProgress: %02d:%02d / %02d:%02d", mins, secs, 
                       current->duration / 60, current->duration % 60);
                fflush(stdout);
                usleep(1000000); // Sleep for 1 second (simulated)
            }
            
            if (!player->stop_flag && player->is_playing) {
                printf("\nSong finished!\n");
                next_song(player);
            }
        } else {
            usleep(100000);
        }
    }
    
    return NULL;
}

// Play a specific song
void play_song(MusicPlayer *player, int index) {
    if (index < 0 || index >= player->song_count) {
        printf("Invalid song index!\n");
        return;
    }
    
    player->current_song_index = index;
    player->is_playing = 1;
    player->is_paused = 0;
    player->stop_flag = 0;
    
    printf("Playing: %s\n", player->playlist[index].title);
}

// Pause current song
void pause_song(MusicPlayer *player) {
    if (player->is_playing && !player->is_paused) {
        player->is_paused = 1;
        printf("Playback paused.\n");
    }
}

// Resume paused song
void resume_song(MusicPlayer *player) {
    if (player->is_playing && player->is_paused) {
        player->is_paused = 0;
        printf("Playback resumed.\n");
    }
}

// Stop playback
void stop_song(MusicPlayer *player) {
    if (player->is_playing) {
        player->is_playing = 0;
        player->is_paused = 0;
        player->stop_flag = 1;
        printf("Playback stopped.\n");
    }
}

// Play next song
void next_song(MusicPlayer *player) {
    if (player->song_count == 0) return;
    
    player->current_song_index = (player->current_song_index + 1) % player->song_count;
    player->is_playing = 1;
    player->is_paused = 0;
    printf("Next song: %s\n", player->playlist[player->current_song_index].title);
}

// Play previous song
void previous_song(MusicPlayer *player) {
    if (player->song_count == 0) return;
    
    player->current_song_index--;
    if (player->current_song_index < 0) {
        player->current_song_index = player->song_count - 1;
    }
    player->is_playing = 1;
    player->is_paused = 0;
    printf("Previous song: %s\n", player->playlist[player->current_song_index].title);
}

// Print help menu
void print_help() {
    printf("\n=== Music Player Controls ===\n");
    printf("  [p] Play/Pause\n");
    printf("  [s] Stop\n");
    printf("  [n] Next song\n");
    printf("  [v] Previous song\n");
    printf("  [l] List playlist\n");
    printf("  [c] Play specific song\n");
    printf("  [h] Help\n");
    printf("  [q] Quit\n");
    printf("=============================\n");
}

// Clear screen
void clear_screen() {
    printf("\033[2J\033[H");
    fflush(stdout);
}

// Signal handler for graceful shutdown
void signal_handler(int sig) {
    printf("\nShutting down...\n");
    player.stop_flag = 1;
    player.is_playing = 0;
}

int main(int argc, char *argv[]) {
    char input[10];
    int song_num;
    
    // Setup signal handler
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Initialize player
    init_player(&player);
    
    printf("=================================\n");
    printf("   Welcome to C Music Player!\n");
    printf("=================================\n");
    
    // Load songs from directory or use default
    const char *music_dir = (argc > 1) ? argv[1] : "./music";
    printf("Loading songs from: %s\n", music_dir);
    
    int loaded = load_songs_from_directory(&player, music_dir);
    if (loaded <= 0) {
        printf("No audio files found. Creating demo playlist...\n");
        // Create demo entries for testing
        strcpy(player.playlist[0].title, "Demo Song 1");
        strcpy(player.playlist[0].artist, "Artist A");
        strcpy(player.playlist[0].filepath, "/demo/song1.mp3");
        player.playlist[0].duration = 180;
        
        strcpy(player.playlist[1].title, "Demo Song 2");
        strcpy(player.playlist[1].artist, "Artist B");
        strcpy(player.playlist[1].filepath, "/demo/song2.mp3");
        player.playlist[1].duration = 240;
        
        strcpy(player.playlist[2].title, "Demo Song 3");
        strcpy(player.playlist[2].artist, "Artist C");
        strcpy(player.playlist[2].filepath, "/demo/song3.mp3");
        player.playlist[2].duration = 200;
        
        player.song_count = 3;
    }
    
    // Start playback thread
    pthread_create(&player.play_thread, NULL, playback_thread, &player);
    
    // Display initial playlist and help
    display_playlist(&player);
    print_help();
    
    // Main command loop
    while (1) {
        printf("\nEnter command: ");
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        // Remove newline
        input[strcspn(input, "\n")] = 0;
        
        switch (input[0]) {
            case 'p':
                if (player.is_playing) {
                    if (player.is_paused) {
                        resume_song(&player);
                    } else {
                        pause_song(&player);
                    }
                } else if (player.song_count > 0) {
                    play_song(&player, player.current_song_index >= 0 ? 
                             player.current_song_index : 0);
                }
                break;
                
            case 's':
                stop_song(&player);
                break;
                
            case 'n':
                next_song(&player);
                break;
                
            case 'v':
                previous_song(&player);
                break;
                
            case 'l':
                display_playlist(&player);
                break;
                
            case 'c':
                printf("Enter song number (1-%d): ", player.song_count);
                if (scanf("%d", &song_num) == 1) {
                    getchar(); // consume newline
                    play_song(&player, song_num - 1);
                }
                break;
                
            case 'h':
                print_help();
                break;
                
            case 'q':
                printf("Goodbye!\n");
                player.stop_flag = 1;
                player.is_playing = 0;
                goto cleanup;
                
            default:
                printf("Unknown command. Type 'h' for help.\n");
        }
    }
    
cleanup:
    // Wait for playback thread to finish
    pthread_join(player.play_thread, NULL);
    
    printf("Music player closed.\n");
    return 0;
}