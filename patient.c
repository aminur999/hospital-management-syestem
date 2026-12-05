/*
 * patient.c - Patient functions + dashboard
 */

#include "hospital.h"

/* ============================================================
 *  7E. PATIENT FUNCTIONS (a patient sees only his/her own data)
 * ============================================================ */

void patientMyInfo(int uidx) {
    int idx = findPatient(users[uidx].patientId);
    printHeader("MY INFORMATION");
    if (idx < 0) { printf("  Your patient record was not found. Please contact the reception.\n"); return; }
    printPatientDetails(&patients[idx]);
}

void patientMyAppointments(int uidx) {
    int i, found = 0, pid = users[uidx].patientId;
    printHeader("MY APPOINTMENTS");
    printf("%-5s %-22s %-12s %-7s %-10s\n", "ApID", "Doctor", "Date", "Serial", "Status");
    printf("-----------------------------------------------------------\n");
    for (i = 0; i < apptCount; i++) {
        if (appts[i].patientId != pid) continue;
        printf("%-5d %-22.22s %-12s %-7d %-10s\n", appts[i].id, getUserName(appts[i].doctorId),
               appts[i].date, appts[i].serial, appts[i].status);
        found = 1;
    }
    if (!found) printf("  You have no appointments yet. Ask the reception to book one.\n");
}

void patientMyPrescriptions(int uidx) {
    int i, found = 0, pid = users[uidx].patientId;
    printHeader("MY PRESCRIPTIONS");
    for (i = 0; i < presCount; i++) {
        if (pres[i].patientId != pid) continue;
        printf("  #%d  %s  (Doctor: %s)\n", pres[i].id, pres[i].date, getUserName(pres[i].doctorId));
        printf("      Medicines: %s\n", pres[i].medicines);
        printf("      Advice   : %s\n\n", pres[i].advice);
        found = 1;
    }
    if (!found) printf("  No prescriptions yet.\n");
}

void patientMyBills(int uidx) {
    int i, found = 0, pid = users[uidx].patientId;
    double totalDue = 0;
    printHeader("MY BILLS AND DUE");
    printBillHeader();
    for (i = 0; i < billCount; i++) {
        if (bills[i].patientId != pid) continue;
        printBillRow(&bills[i]);
        totalDue += bills[i].due;
        found = 1;
    }
    if (!found) printf("  No bills yet.\n");
    else printf("\n  YOUR TOTAL DUE : %.2f\n", totalDue);
}

void patientMyPayments(int uidx) {
    int i, found = 0, pid = users[uidx].patientId;
    double total = 0;
    printHeader("MY PAYMENT HISTORY");
    printf("%-6s %-7s %-10s %-9s %-12s\n", "PayID", "BillID", "Amount", "Method", "Date");
    printf("----------------------------------------------------\n");
    for (i = 0; i < payCount; i++) {
        if (pays[i].patientId != pid) continue;
        printf("%-6d %-7d %-10.2f %-9s %-12s\n", pays[i].id, pays[i].billId,
               pays[i].amount, pays[i].method, pays[i].date);
        total += pays[i].amount;
        found = 1;
    }
    if (!found) printf("  No payments yet.\n");
    else printf("\n  TOTAL PAID : %.2f\n", total);
}


int patientDashboard(int uidx) {
    const char *items[5] = {
        "My Information", "My Appointments", "My Prescriptions",
        "My Bills and Due", "My Payment History"
    };
    while (1) {
        switch (dashboardChoice("PATIENT DASHBOARD", uidx, items, 5)) {
            case 1: patientMyInfo(uidx);          pauseScreen(); break;
            case 2: patientMyAppointments(uidx);  pauseScreen(); break;
            case 3: patientMyPrescriptions(uidx); pauseScreen(); break;
            case 4: patientMyBills(uidx);         pauseScreen(); break;
            case 5: patientMyPayments(uidx);      pauseScreen(); break;
            case 6: return ACT_BACK;
            case 7: return ACT_LOGOUT;
            case 0: return ACT_EXIT;
        }
    }
}
