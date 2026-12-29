#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <linux/input.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <unistd.h>

extern char **environ;

static void play(char *sound) {
	char *args[] = {"pw-play", "--", sound, NULL};
	pid_t pid;
	int error = posix_spawnp(&pid, args[0], NULL, NULL, args, environ);
	if (error) {
		fprintf(stderr, "pw-play: %s\n", strerror(error));
		exit(1);
	}
}

int main(int argc, char **argv) {
	char *sound = getenv("sound");
	if (!sound || !*sound || argc > 2) {
		fprintf(stderr, "Usage: sound=/path/to/file.wav %s [/dev/input/eventN]\n", argv[0]);
		return 1;
	}
	if (access(sound, R_OK) < 0) {
		perror(sound);
		return 1;
	}
	signal(SIGCHLD, SIG_IGN);

	// udev creates one keyscreams-* link per keyboard.
	int watch = -1;
	if (argc == 1) {
		watch = inotify_init1(IN_CLOEXEC);
		if (watch < 0 || inotify_add_watch(watch, "/dev/input",
		    IN_CREATE | IN_DELETE | IN_MOVED_TO | IN_ATTRIB) < 0) {
			perror("Watching /dev/input");
			return 1;
		}
	}

	for (;;) {
		glob_t paths = {0};
		if (argc == 1) glob("/dev/input/keyscreams-*", 0, NULL, &paths);
		size_t count = argc == 2 ? 1 : paths.gl_pathc;
		struct pollfd fds[count + 1];
		fds[0] = (struct pollfd){watch, POLLIN, 0};
		size_t n = 1;
		for (size_t i = 0; i < count; i++) {
			char *path = argc == 2 ? argv[1] : paths.gl_pathv[i];
			int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
			if (fd < 0) perror(path);
			else fds[n++] = (struct pollfd){fd, POLLIN, 0};
		}
		globfree(&paths);
		if (n == 1 && argc == 2) return 1;
		if (!count) fprintf(stderr, "No keyboard links. Check 70-keyscreams.rules.\n");

		// Rebuild the small list whenever the input devices change.
		for (;;) {
			if (poll(fds, n, -1) < 0) {
				if (errno == EINTR) continue;
				perror("poll");
				return 1;
			}
			if (fds[0].revents) {
				char changes[4096];
				if (read(watch, changes, sizeof changes) < 0) {
					perror("inotify");
					return 1;
				}
				break;
			}
			for (size_t i = 1; i < n; i++) {
				if (!fds[i].revents) continue;
				struct input_event ev;
				ssize_t bytes = read(fds[i].fd, &ev, sizeof ev);
				if (bytes < 0 && (errno == EINTR || errno == EAGAIN)) continue;
				if (bytes != sizeof ev) {
					if (argc == 2) return 1;
					close(fds[i].fd);
					fds[i].fd = -1;
				} else if (ev.type == EV_KEY && ev.value == 1) {
					play(sound);
				}
			}
		}
		for (size_t i = 1; i < n; i++) close(fds[i].fd);
	}
}
