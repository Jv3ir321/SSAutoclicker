#define _DEFAULT_SOURCE
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

/*DEFINES */
#define AC_VERSION "0.0.1"
#define CTRL_KEY(k) ((k) & 0x1f)
#define F1_KEY "\x1bOP"

struct termios orig_termios;

void die(char *s) {
  perror(s);
  exit(1);
}

void drawInterface() {
  char welcomeMessage[] = "Welcome to AC 0.0.1!!\r\n\n";
  char options[] = "Press CTRL+A to activate the autoclicker!!\r\n";
  char quit[] = "Press CTRL + Q to quit";

  write(STDOUT_FILENO, welcomeMessage, sizeof(welcomeMessage));
  write(STDOUT_FILENO, options, sizeof(options));
  write(STDOUT_FILENO, quit, sizeof(quit));
  write(STDOUT_FILENO, "\x1b[H", 3);
}

void disableRawMode() { tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios); }

void refreshScreen() {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);
}
void enableRawMode() {
  tcgetattr(STDIN_FILENO, &orig_termios);
  atexit(disableRawMode);

  struct termios raw = orig_termios;
  raw.c_iflag &= ~(IXON | ICRNL | BRKINT | ISTRIP | INPCK);
  raw.c_oflag &= ~(OPOST);
  raw.c_lflag &= ~(ECHO | ICANON | ISIG | IEXTEN);
  raw.c_cc[VTIME] = 1;
  raw.c_cc[VMIN] = 0;

  tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

char readKey() {
  int nread;
  char c;

  while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
    if (nread == -1 && errno != EAGAIN) {
      die("read");
    }
  }
  return c;
}

int fd = -1;
int autoclick_enabled = 0;


void init_uinput() {
    fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (fd < 0) {
        perror("open /dev/uinput");
        exit(1);
    }

    ioctl(fd, UI_SET_EVBIT, EV_KEY);
    ioctl(fd, UI_SET_EVBIT, EV_SYN);

    ioctl(fd, UI_SET_KEYBIT, BTN_LEFT);

    struct uinput_setup us;
    memset(&us, 0, sizeof(us));
    snprintf(us.name, UINPUT_MAX_NAME_SIZE, "autoclicker");
    us.id.bustype = BUS_USB;
    us.id.vendor  = 0x1234;
    us.id.product = 0x5678;
    us.id.version = 1;

    ioctl(fd, UI_DEV_SETUP, &us);

    ioctl(fd, UI_DEV_CREATE);

    usleep(100000);  // esperar a que se cree
}

void do_click_once() {
    struct input_event ev;
        memset(&ev, 0, sizeof(ev));
              ev.type = EV_KEY;
              ev.code = BTN_LEFT;
              ev.value = 1;
              write(fd, &ev, sizeof(ev));
        memset(&ev, 0, sizeof(ev));
            ev.type = EV_SYN;
            ev.code = SYN_REPORT;
            write(fd, &ev, sizeof(ev));
        memset(&ev, 0, sizeof(ev));
            ev.type = EV_KEY;
            ev.code = BTN_LEFT;
            ev.value = 0;
            write(fd, &ev, sizeof(ev));
        memset(&ev, 0, sizeof(ev));
            ev.type = EV_SYN;
            ev.code = SYN_REPORT;
        write(fd, &ev, sizeof(ev));
}

void proccesKey() {
  char c = readKey();

  switch (c) {
    case CTRL_KEY('q'):
        refreshScreen();
        exit(0);
        break;
    case CTRL_KEY('a'):
    autoclick_enabled = !autoclick_enabled;
    break;
  }
}


int main() {
  enableRawMode();
  init_uinput();
  while (1) {

    refreshScreen();
    drawInterface();
    proccesKey();

    if (autoclick_enabled) {
        do_click_once();
    }
   usleep(100000);
  }

  return 0;
}
