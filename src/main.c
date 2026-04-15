#include "catalog.h"
#include "solver.h"
#include "ui.h"

#include <stdbool.h>

static void show_about(void) {
    ui_clear();
    ui_println("TI-84 Physics Solver");
    ui_println("--------------------");
    ui_println("- Equation solver");
    ui_println("- Equation viewer");
    ui_println("- Constant viewer");
    ui_println("Use Up/Down in menus.");
    ui_println("Press Enter to pick.");
    ui_println("Press Clear to go back.");
    ui_println("Type q to cancel number");
    ui_println("entry in solver mode.");
    ui_wait_for_key();
}

int main(void) {
    static const char *const main_menu[] = {
        "Equation Solver",
        "Equation Viewer",
        "Constant Viewer",
        "Symbol Debug Viewer",
        "About",
        "Exit"
    };

    while (true) {
        int choice = ui_select_from_items("Physics Solver", main_menu, 6U);

        if (choice < 0 || choice == 5) {
            break;
        }

        switch (choice) {
            case 0:
                solver_run();
                break;
            case 1:
                catalog_view_equations();
                break;
            case 2:
                catalog_view_constants();
                break;
            case 3:
                ui_symbol_debug_viewer();
                break;
            case 4:
                show_about();
                break;
            default:
                break;
        }
    }

    return 0;
}
