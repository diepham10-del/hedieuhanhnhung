
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <sys/select.h>

#define BUZZER_DEV "/dev/smart_med_buzzer"
#define BUTTON_DEV "/dev/smart_med_button"
#define WDT_DEV    "/dev/smart_med_wdt"
#define LCD_DEV    "/dev/smart_med_lcd"
#define UART_DEV   "/dev/smart_med_uart"

int fd_buzzer = -1;
int fd_button = -1;
int fd_wdt    = -1;
int fd_lcd    = -1;
int fd_uart   = -1;

int cur_hour = 0;
int cur_min  = 0;
int cur_sec  = 0;

int alarm_hour = 8;
int alarm_min  = 30;

int is_ringing = 0;
int confirmed  = 0;
int request_next_schedule = 0;
int system_paused = 0;
int input_active = 0;

char medicine[32] = "Thuoc A";

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void lcd_show(const char *line1, const char *line2)
{
    char lcd_buffer[40];

    if (fd_lcd < 0)
        return;

    snprintf(lcd_buffer, sizeof(lcd_buffer), "%-16.16s%-16.16s", line1, line2);
    write(fd_lcd, lcd_buffer, 32);
}

void buzzer_on(void)
{
    if (fd_buzzer >= 0)
        write(fd_buzzer, "1", 1);
}

void buzzer_off(void)
{
    if (fd_buzzer >= 0)
        write(fd_buzzer, "0", 1);
}

void watchdog_kick(void)
{
    if (fd_wdt >= 0)
        write(fd_wdt, "W", 1);
}

void uart_send(const char *msg)
{
    return;
}

/*
 * Button da test:
 * Khong bam -> 11
 * Bam P8_11 -> 01
 * Nen nut da bam khi status[0] == '0'
 */
int button_pressed(void)
{
    char status[3];

    if (fd_button < 0)
        return 0;

    memset(status, 0, sizeof(status));

    lseek(fd_button, 0, SEEK_SET);

    if (read(fd_button, status, 2) < 1)
        return 0;

    return status[0] == '0';
}

int parse_time_hhmm(const char *str, int *h, int *m)
{
    int hour, min;

    if (sscanf(str, "%d:%d", &hour, &min) != 2)
        return -1;

    if (hour < 0 || hour > 23 || min < 0 || min > 59)
        return -1;

    *h = hour;
    *m = min;
    return 0;
}

void increase_time(void)
{
    cur_sec++;

    if (cur_sec >= 60) {
        cur_sec = 0;
        cur_min++;
    }

    if (cur_min >= 60) {
        cur_min = 0;
        cur_hour++;
    }

    if (cur_hour >= 24) {
        cur_hour = 0;
    }
}

/*
 * Nhap lich tiep theo trong 30 giay.
 * Dinh dang:
 * 09:30 Thuoc B
 */
int input_next_schedule_30s(void)
{
    fd_set readfds;
    struct timeval timeout;
    char input[100];
    int new_h, new_m;
    char new_med[32];

    input_active = 1;

    printf("\n=== NHAP LICH HEN TIEP THEO ===\n");
    printf("Nhap trong 30 giay. Vi du: 09:30 Thuoc B\n");
    printf("Lich hen tiep theo: ");
    fflush(stdout);

    lcd_show("Nhap lich hen", "Trong 30 giay");

    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    timeout.tv_sec = 30;
    timeout.tv_usec = 0;

    int ret = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout);

    if (ret == 0) {
        printf("\n[APP] Qua 30 giay khong nhap lich hen moi.\n");
        input_active = 0;
        return 0;
    }

    if (ret < 0) {
        perror("select");
        input_active = 0;
        return 0;
    }

    if (fgets(input, sizeof(input), stdin) == NULL) {
        input_active = 0;
        return 0;
    }

    memset(new_med, 0, sizeof(new_med));

    if (sscanf(input, "%d:%d %31[^\n]", &new_h, &new_m, new_med) < 2) {
        printf("[APP] Sai dinh dang. Vi du dung: 09:30 Thuoc B\n");
        input_active = 0;
        return 0;
    }

    if (new_h < 0 || new_h > 23 || new_m < 0 || new_m > 59) {
        printf("[APP] Gio khong hop le.\n");
        input_active = 0;
        return 0;
    }

    pthread_mutex_lock(&lock);

    alarm_hour = new_h;
    alarm_min = new_m;

    if (strlen(new_med) > 0) {
        strncpy(medicine, new_med, sizeof(medicine) - 1);
        medicine[sizeof(medicine) - 1] = '\0';
    }

    confirmed = 0;
    is_ringing = 0;
    request_next_schedule = 0;
    system_paused = 0;

    pthread_mutex_unlock(&lock);

    printf("[APP] Da cap nhat lich hen moi: %02d:%02d - %s\n",
           alarm_hour, alarm_min, medicine);

    lcd_show("DA CAP NHAT", medicine);

    {
        char uart_msg[128];
        snprintf(uart_msg, sizeof(uart_msg),
                 "UPDATE: %02d:%02d %s\n", alarm_hour, alarm_min, medicine);
        uart_send(uart_msg);
    }

    sleep(2);

    input_active = 0;
    return 1;
}

/* LUONG WATCHDOG */
void* watchdog_task(void* arg)
{
    while (1) {
        watchdog_kick();
        sleep(5);
    }

    return NULL;
}

/* LUONG BUTTON */
void* button_task(void* arg)
{
    while (1) {
        if (button_pressed()) {
            pthread_mutex_lock(&lock);

            if (is_ringing == 1) {
                printf("\n[BUTTON] Da bam nut xac nhan da uong thuoc\n");

                buzzer_off();

                is_ringing = 0;
                confirmed = 1;
                request_next_schedule = 1;

                lcd_show("DA UONG THUOC", "CAM ON");
                uart_send("CONFIRMED: DA UONG THUOC\n");
            }
            else if (system_paused == 1 && input_active == 0) {
                printf("\n[BUTTON] He thong dang tam dung. Bam nut de tiep tuc.\n");

                system_paused = 0;
                request_next_schedule = 1;

                lcd_show("TIEP TUC", "NHAP LICH HEN");
            }

            pthread_mutex_unlock(&lock);

            sleep(1);
        }

        usleep(100000);
    }

    return NULL;
}

int main(void)
{
    char input[64];
    char line1[17];
    char line2[17];

    pthread_t thread_wdt;
    pthread_t thread_btn;

    printf("=== HE THONG SMART MED STARTING ===\n");

    fd_buzzer = open(BUZZER_DEV, O_RDWR);
    fd_button = open(BUTTON_DEV, O_RDWR);
    fd_wdt    = open(WDT_DEV, O_RDWR);
    fd_lcd    = open(LCD_DEV, O_RDWR);
    fd_uart   = open(UART_DEV, O_RDWR);

    if (fd_buzzer < 0 || fd_button < 0 || fd_wdt < 0 || fd_lcd < 0) {
        printf("Loi: Chua chay ./load_drivers.sh hoac thieu file .ko!\n");
        printf("Hay chay: sh ./load_drivers.sh\n");
        return -1;
    }

    buzzer_off();

    if (fd_uart >= 0)
        uart_send("SMART_MED_START\n");

    printf("Nhap gio hien tai theo dinh dang HH:MM. VD: 09:14\n");
    printf("Gio hien tai: ");
    fflush(stdout);

    fgets(input, sizeof(input), stdin);
    while (parse_time_hhmm(input, &cur_hour, &cur_min) != 0) {
        printf("Sai dinh dang. Nhap lai gio hien tai HH:MM: ");
        fflush(stdout);
        fgets(input, sizeof(input), stdin);
    }

    cur_sec = 0;

    printf("Nhap gio hen uong thuoc theo dinh dang HH:MM. VD: 09:15\n");
    printf("Gio hen: ");
    fflush(stdout);

    fgets(input, sizeof(input), stdin);
    while (parse_time_hhmm(input, &alarm_hour, &alarm_min) != 0) {
        printf("Sai dinh dang. Nhap lai gio hen HH:MM: ");
        fflush(stdout);
        fgets(input, sizeof(input), stdin);
    }

    printf("Nhap ten thuoc. VD: Thuoc A\n");
    printf("Ten thuoc: ");
    fflush(stdout);

    fgets(medicine, sizeof(medicine), stdin);
    medicine[strcspn(medicine, "\r\n")] = '\0';

    if (strlen(medicine) == 0)
        strcpy(medicine, "Thuoc A");

    printf("\n=== SMART MED RUNNING ===\n");
    printf("Gio hien tai: %02d:%02d:%02d\n", cur_hour, cur_min, cur_sec);
    printf("Gio hen     : %02d:%02d\n", alarm_hour, alarm_min);
    printf("Thuoc       : %s\n", medicine);
    printf("Den gio hen, buzzer se keu. Bam button de xac nhan.\n\n");

    pthread_create(&thread_wdt, NULL, watchdog_task, NULL);
    pthread_create(&thread_btn, NULL, button_task, NULL);

    while (1) {
        /*
         * Sau khi da uong thuoc, app yeu cau nhap lich moi.
         * Neu khong nhap trong 30s thi tam dung.
         */
        if (request_next_schedule == 1) {
            int ok;

            ok = input_next_schedule_30s();

            if (ok == 0) {
                pthread_mutex_lock(&lock);

                system_paused = 1;
                request_next_schedule = 0;
                is_ringing = 0;

                pthread_mutex_unlock(&lock);

                buzzer_off();
                lcd_show("HE THONG", "TAM DUNG");

                printf("[APP] He thong tam dung. Bam button de tiep tuc nhap lich hen moi.\n");
                uart_send("PAUSED: HE THONG TAM DUNG\n");
            }
        }

        pthread_mutex_lock(&lock);

        if (system_paused == 1) {
            pthread_mutex_unlock(&lock);
            sleep(1);
            continue;
        }

        if (cur_hour == alarm_hour &&
            cur_min == alarm_min &&
            is_ringing == 0 &&
            confirmed == 0) {

            printf("\n[APP] DEN GIO UONG THUOC: %s\n", medicine);

            is_ringing = 1;

            lcd_show("DEN GIO UONG", medicine);
            buzzer_on();

            {
                char uart_msg[128];
                snprintf(uart_msg, sizeof(uart_msg),
                         "ALERT: DEN GIO UONG THUOC %s\n", medicine);
                uart_send(uart_msg);
            }
        }

        if (is_ringing == 0) {
            snprintf(line1, sizeof(line1),
                     "Now %02d:%02d:%02d", cur_hour, cur_min, cur_sec);

            snprintf(line2, sizeof(line2),
                     "Hen %02d:%02d %s", alarm_hour, alarm_min, medicine);

            lcd_show(line1, line2);
        }

        printf("[STATUS] Gio: %02d:%02d:%02d | Hen: %02d:%02d | Thuoc: %s | Ring=%d | Confirm=%d | Pause=%d\n",
               cur_hour, cur_min, cur_sec,
               alarm_hour, alarm_min, medicine,
               is_ringing, confirmed, system_paused);

        pthread_mutex_unlock(&lock);

        sleep(1);

        pthread_mutex_lock(&lock);

        increase_time();

        if (!(cur_hour == alarm_hour && cur_min == alarm_min)) {
            confirmed = 0;
        }

        pthread_mutex_unlock(&lock);
    }

    close(fd_buzzer);
    close(fd_button);
    close(fd_wdt);
    close(fd_lcd);
    close(fd_uart);

    return 0;
}
