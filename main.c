/*
 * main.c - starts the program, main menu, opens the right dashboard
 */

#include "hospital.h"

/* opens the dashboard that matches the user's role */
int runDashboard(int uidx) {
    switch (users[uidx].role) {
        case ROLE_ADMIN:        return adminDashboard(uidx);
        case ROLE_RECEPTIONIST: return receptionistDashboard(uidx);
        case ROLE_DOCTOR:       return doctorDashboard(uidx);
        case ROLE_ACCOUNTANT:   return accountantDashboard(uidx);
        default:                return patientDashboard(uidx);
    }
}

int main(void) {
    int choice, idx, action;

    loadAll();          /* read all CSV files into memory */
    seedAdmin();        /* make sure the fixed admin exists */
    saveAll();          /* creates any CSV file that is missing */

    while (1) {
        printHeader("MAIN MENU");
        printDataFolder();
        printf("\n");
        printf("  1. Login\n  2. Register (create new account)\n");
        printf("  3. Forgot Password\n  0. Exit\n");
        choice = readInt("\nChoose an option: ", 0, 3);

        if (choice == 0) break;
        if (choice == 2) { registerUser();   pauseScreen(); continue; }
        if (choice == 3) { forgotPassword(); pauseScreen(); continue; }

        idx = loginUser();
        if (idx < 0) { pauseScreen(); continue; }

        action = runDashboard(idx);
        if (action == ACT_EXIT) break;
        if (action == ACT_LOGOUT) {
            printf("\n  Logged out successfully.\n");
            pauseScreen();
        }
        /* ACT_BACK: simply show the main menu again */
    }

    saveAll();
    printf("\n  Thank you for using Hospital Management System. Goodbye!\n");
    return 0;
}
