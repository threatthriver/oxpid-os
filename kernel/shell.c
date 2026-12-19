#include "shell.h"
#include "vga.h"
#include "keyboard.h"
#include "timer.h"
#include "string.h"
#include "ports.h"
#include "pmm.h"
#include "heap.h"
#include "rtc.h"
#include "biz_store.h"

#define CMD_BUF_SIZE 128
#define MAX_ARGS     8

static int split_args(char *line, char *argv[], int max_args) {
    int argc = 0;
    char *p = line;

    while (*p && argc < max_args) {
        while (*p && is_space(*p)) {
            p++;
        }
        if (!*p) {
            break;
        }
        argv[argc++] = p;
        while (*p && !is_space(*p)) {
            p++;
        }
        if (*p) {
            *p++ = '\0';
        }
    }
    return argc;
}

static void print_prompt(void) {
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_write("oxpid");
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_write("@msme");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_write(":~$ ");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
}

static void cmd_help(void) {
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_writeln("OXPID OS v0.2 - Available Commands:");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_writeln("  help                        Show this help menu");
    vga_writeln("  about                       About OXPID OS");
    vga_writeln("  uname                       Show kernel version");
    vga_writeln("  uptime                      Show system uptime");
    vga_writeln("  clear                       Clear the screen");
    vga_writeln("  echo <text...>              Print text");
    vga_writeln("  gst <amt> <rate> [inter]    Calculate CGST/SGST or IGST");
    vga_writeln("  inv list                    List inventory items");
    vga_writeln("  inv add <name> <qty> <inr>  Add/update stock item");
    vga_writeln("  bill <party> <amt> <gst%>   Create GST invoice in ledger");
    vga_writeln("  bills                       List all session invoices");
    vga_writeln("  mem                         Show PMM & heap memory usage");
    vga_writeln("  time                        Show current date/time in IST");
    vga_writeln("  save                        Persist stock & bills to disk (BitFS)");
    vga_writeln("  load                        Load stock & bills from disk (BitFS)");
    vga_writeln("  reboot                      Reboot machine");
    vga_writeln("  halt                        Halt CPU safely");
}

static void cmd_gst(int argc, char *argv[]) {
    uint32_t amt, rate, tax, total;
    bool is_inter = false;

    if (argc < 3) {
        vga_writeln("Usage: gst <amount_inr> <rate_percent> [inter]");
        return;
    }
    amt  = atoi_u32(argv[1]);
    rate = atoi_u32(argv[2]);
    if (argc >= 4 && strcmp(argv[3], "inter") == 0) {
        is_inter = true;
    }

    tax   = (amt * rate) / 100;
    total = amt + tax;

    vga_write("Base Amount : Rs. "); vga_write_uint(amt); vga_putchar('\n');
    if (is_inter) {
        vga_write("IGST ("); vga_write_uint(rate); vga_write("%)   : Rs. "); vga_write_uint(tax); vga_putchar('\n');
    } else {
        vga_write("CGST ("); vga_write_uint(rate / 2); vga_write("%)   : Rs. "); vga_write_uint(tax / 2); vga_putchar('\n');
        vga_write("SGST ("); vga_write_uint(rate / 2); vga_write("%)   : Rs. "); vga_write_uint(tax - (tax / 2)); vga_putchar('\n');
    }
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_write("Grand Total : Rs. "); vga_write_uint(total); vga_putchar('\n');
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
}

static void cmd_inv(int argc, char *argv[]) {
    size_t i, count;
    if (argc < 2 || strcmp(argv[1], "list") == 0) {
        count = biz_inv_count();
        vga_set_color(VGA_YELLOW, VGA_BLACK);
        vga_writeln("Item                     Qty      Price(Rs)");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        vga_writeln("--------------------------------------------");
        for (i = 0; i < count; i++) {
            const struct inventory_item *it = biz_inv_get(i);
            size_t len = strlen(it->name);
            vga_write(it->name);
            while (len++ < 25) {
                vga_putchar(' ');
            }
            vga_write_uint(it->qty);
            vga_write("\t   ");
            vga_write_uint(it->unit_price);
            if (it->qty < 20) {
                vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
                vga_write("  [LOW]");
                vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
            }
            vga_putchar('\n');
        }
        return;
    }
    if (strcmp(argv[1], "add") == 0 && argc >= 5) {
        uint32_t qty = atoi_u32(argv[3]);
        uint32_t price = atoi_u32(argv[4]);
        if (biz_inv_add(argv[2], qty, price)) {
            vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
            vga_writeln("Stock updated.");
            vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        } else {
            vga_writeln("Error: inventory full or invalid item.");
        }
        return;
    }
    vga_writeln("Usage: inv list | inv add <name> <qty> <price_inr>");
}

static void cmd_bill(int argc, char *argv[]) {
    struct invoice_entry inv;
    if (argc < 4) {
        vga_writeln("Usage: bill <party_name> <amount_inr> <gst_percent>");
        return;
    }
    if (biz_bill_add(argv[1], atoi_u32(argv[2]), atoi_u32(argv[3]), &inv)) {
        vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
        vga_write("Invoice #"); vga_write_uint(inv.id); vga_writeln(" created.");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        vga_write("  Party : "); vga_writeln(inv.party);
        vga_write("  Base  : Rs. "); vga_write_uint(inv.base_amount); vga_putchar('\n');
        vga_write("  GST   : Rs. "); vga_write_uint(inv.tax_amount); vga_putchar('\n');
        vga_write("  Total : Rs. "); vga_write_uint(inv.total_amount); vga_putchar('\n');
    } else {
        vga_writeln("Error: invoice ledger is full.");
    }
}

static void cmd_bills(void) {
    size_t i;
    size_t count = biz_bill_count();
    if (count == 0) {
        vga_writeln("No invoices yet. Use: bill <party> <amount> <gst%>");
        return;
    }
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_writeln("ID     Party                Base     GST      Total(Rs)");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_writeln("-------------------------------------------------------");
    for (i = 0; i < count; i++) {
        const struct invoice_entry *inv = biz_bill_get(i);
        vga_write_uint(inv->id); vga_write("   ");
        vga_write(inv->party); vga_write("\t   ");
        vga_write_uint(inv->base_amount); vga_write("    ");
        vga_write_uint(inv->tax_amount); vga_write("      ");
        vga_write_uint(inv->total_amount); vga_putchar('\n');
    }
}

static void execute_command(char *line) {
    char *argv[MAX_ARGS];
    int argc = split_args(line, argv, MAX_ARGS);
    int i;

    if (argc == 0) {
        return;
    }

    if (strcmp(argv[0], "help") == 0) {
        cmd_help();
    } else if (strcmp(argv[0], "about") == 0) {
        vga_writeln("OXPID OS v0.2 (x86 Bare-Metal Kernel)");
        vga_writeln("Built from scratch in Assembly + freestanding C for Indian SMBs.");
    } else if (strcmp(argv[0], "uname") == 0) {
        vga_writeln("OXPID-OS 0.2.0-i686 x86 bare-metal (Multiboot1)");
    } else if (strcmp(argv[0], "uptime") == 0) {
        vga_write("Uptime: ");
        vga_write_uint(timer_get_seconds());
        vga_writeln(" seconds");
    } else if (strcmp(argv[0], "clear") == 0) {
        vga_clear();
    } else if (strcmp(argv[0], "echo") == 0) {
        for (i = 1; i < argc; i++) {
            vga_write(argv[i]);
            if (i + 1 < argc) {
                vga_putchar(' ');
            }
        }
        vga_putchar('\n');
    } else if (strcmp(argv[0], "gst") == 0) {
        cmd_gst(argc, argv);
    } else if (strcmp(argv[0], "inv") == 0) {
        cmd_inv(argc, argv);
    } else if (strcmp(argv[0], "bill") == 0) {
        cmd_bill(argc, argv);
    } else if (strcmp(argv[0], "bills") == 0) {
        cmd_bills();
    } else if (strcmp(argv[0], "mem") == 0) {
        vga_write("PMM Frames : ");
        vga_write_uint(pmm_get_used_frames());
        vga_write(" / ");
        vga_write_uint(pmm_get_total_frames());
        vga_writeln(" used (4 KiB each)");
        vga_write("Kernel Heap: ");
        vga_write_uint((uint32_t)heap_get_used());
        vga_write(" / ");
        vga_write_uint((uint32_t)heap_get_total());
        vga_writeln(" bytes used");
    } else if (strcmp(argv[0], "time") == 0) {
        struct rtc_time t;
        rtc_read_ist(&t);
        vga_write("IST: ");
        vga_write_uint(t.year);
        vga_putchar('-');
        if (t.month < 10) { vga_putchar('0'); }
        vga_write_uint(t.month);
        vga_putchar('-');
        if (t.day < 10) { vga_putchar('0'); }
        vga_write_uint(t.day);
        vga_putchar(' ');
        if (t.hour < 10) { vga_putchar('0'); }
        vga_write_uint(t.hour);
        vga_putchar(':');
        if (t.minute < 10) { vga_putchar('0'); }
        vga_write_uint(t.minute);
        vga_putchar(':');
        if (t.second < 10) { vga_putchar('0'); }
        vga_write_uint(t.second);
        vga_writeln(" IST");
    } else if (strcmp(argv[0], "save") == 0) {
        if (biz_store_save()) {
            vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
            vga_writeln("[OK] Inventory & GST ledger saved to disk (BitFS).");
            vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        } else {
            vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
            vga_writeln("[ERR] ATA write failed. Attach a raw disk image in QEMU.");
            vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        }
    } else if (strcmp(argv[0], "load") == 0) {
        if (biz_store_load()) {
            vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
            vga_writeln("[OK] Inventory & GST ledger loaded from disk (BitFS).");
            vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        } else {
            vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
            vga_writeln("[ERR] No valid BitFS snapshot found on disk.");
            vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        }
    } else if (strcmp(argv[0], "reboot") == 0) {
        vga_writeln("Rebooting...");
        outb(0x64, 0xFE); /* Keyboard controller CPU reset pulse */
    } else if (strcmp(argv[0], "halt") == 0) {
        vga_writeln("System halted. Safe to power off.");
        for (;;) {
#if defined(__i386__) || defined(__x86_64__)
            __asm__ volatile ("cli; hlt");
#endif
        }
    } else {
        vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
        vga_write("Unknown command: ");
        vga_writeln(argv[0]);
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        vga_writeln("Type 'help' to list available commands.");
    }
}

void shell_run(void) {
    char buf[CMD_BUF_SIZE];
    size_t len = 0;

    print_prompt();
    for (;;) {
        char c = keyboard_getchar();

        if (c == '\n') {
            vga_putchar('\n');
            buf[len] = '\0';
            execute_command(buf);
            len = 0;
            print_prompt();
        } else if (c == '\b') {
            if (len > 0) {
                len--;
                vga_backspace();
            }
        } else if (c >= 32 && c < 127 && len + 1 < CMD_BUF_SIZE) {
            buf[len++] = c;
            vga_putchar(c);
        }
    }
}
