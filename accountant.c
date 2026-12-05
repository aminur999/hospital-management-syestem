/*
 * accountant.c - Accountant functions + dashboard
 */

#include "hospital.h"

/* ============================================================
 *  7D. ACCOUNTANT FUNCTIONS
 * ============================================================ */

void generateBill(void) {
    int patId;
    Bill b;
    printHeader("GENERATE PATIENT BILL");
    if (billCount >= MAX_BILLS) { printf("  Bill limit reached.\n"); return; }
    patId = readInt("Patient ID : ", 1, 999999);
    if (findPatient(patId) < 0) { printf("  Patient not found.\n"); return; }
    printf("  Patient: %s\n\n", getPatientName(patId));

    memset(&b, 0, sizeof b);
    readRequired("Bill for (example: Consultation, Lab Test) : ", b.description, sizeof b.description);
    b.total = readMoney("Amount : ", 10000000.0);
    b.id = nextBillId();
    b.patientId = patId;
    b.paid = 0;
    b.due = b.total;
    safeCopy(b.status, "Unpaid", sizeof b.status);
    getToday(b.date);
    bills[billCount++] = b;
    saveBills();

    printf("\n  ------------------ BILL ------------------\n");
    printf("  Bill ID     : %d\n", b.id);
    printf("  Date        : %s\n", b.date);
    printf("  Patient     : %s (ID %d)\n", getPatientName(patId), patId);
    printf("  Description : %s\n", b.description);
    printf("  Total       : %.2f\n", b.total);
    printf("  Status      : %s\n", b.status);
    printf("  ------------------------------------------\n");
}

void receivePayment(int accId) {
    int billId, idx, choice;
    double amount;
    Payment p;
    Bill *b;

    printHeader("RECEIVE PAYMENT");
    if (payCount >= MAX_PAYS) { printf("  Payment limit reached.\n"); return; }
    billId = readInt("Bill ID : ", 1, 999999);
    idx = findBill(billId);
    if (idx < 0) { printf("  Bill not found.\n"); return; }
    b = &bills[idx];
    printf("\n");
    printBillHeader();
    printBillRow(b);
    if (b->due < 0.005) { printf("\n  This bill is already fully paid.\n"); return; }

    while (1) {
        amount = readMoney("\nPayment amount : ", 10000000.0);
        if (amount > b->due + 0.001) {
            printf("  Amount is more than the due (%.2f).\n", b->due);
            continue;
        }
        break;
    }
    printf("  1. Cash\n  2. Card\n  3. Mobile Banking\n");
    choice = readInt("Payment method: ", 1, 3);

    b->paid += amount;
    b->due -= amount;
    if (b->due < 0.005) { b->due = 0; safeCopy(b->status, "Paid", sizeof b->status); }
    else safeCopy(b->status, "Partial", sizeof b->status);

    p.id = nextPayId();
    p.billId = b->id;
    p.patientId = b->patientId;
    p.amount = amount;
    safeCopy(p.method, choice == 1 ? "Cash" : (choice == 2 ? "Card" : "Mobile"), sizeof p.method);
    getToday(p.date);
    p.receivedBy = accId;
    pays[payCount++] = p;

    saveBills();
    savePayments();

    printf("\n  ---------------- RECEIPT -----------------\n");
    printf("  Payment ID : %d\n", p.id);
    printf("  Date       : %s\n", p.date);
    printf("  Patient    : %s\n", getPatientName(p.patientId));
    printf("  Bill ID    : %d\n", p.billId);
    printf("  Paid now   : %.2f (%s)\n", p.amount, p.method);
    printf("  Remaining  : %.2f\n", b->due);
    printf("  Status     : %s\n", b->status);
    printf("  ------------------------------------------\n");
}

void viewDuePayments(void) {
    int i, found = 0;
    double totalDue = 0;
    printHeader("DUE PAYMENTS");
    printBillHeader();
    for (i = 0; i < billCount; i++) {
        if (bills[i].due > 0.005) {
            printBillRow(&bills[i]);
            totalDue += bills[i].due;
            found = 1;
        }
    }
    if (!found) printf("  No due payments. All bills are paid.\n");
    else printf("\n  TOTAL DUE : %.2f\n", totalDue);
}

void paymentReport(void) {
    int i, cash = 0, card = 0, mobile = 0;
    double total = 0, cashAmt = 0, cardAmt = 0, mobAmt = 0;
    printHeader("PAYMENT REPORT");
    if (payCount == 0) { printf("  No payments received yet.\n"); return; }
    printf("%-6s %-6s %-18s %-10s %-9s %-12s %-12s\n",
           "PayID", "BillID", "Patient", "Amount", "Method", "Date", "Received by");
    printf("--------------------------------------------------------------------------------------\n");
    for (i = 0; i < payCount; i++) {
        printf("%-6d %-6d %-18.18s %-10.2f %-9s %-12s %-12.12s\n", pays[i].id, pays[i].billId,
               getPatientName(pays[i].patientId), pays[i].amount, pays[i].method,
               pays[i].date, getUserName(pays[i].receivedBy));
        total += pays[i].amount;
        if (strcmp(pays[i].method, "Cash") == 0) { cash++; cashAmt += pays[i].amount; }
        else if (strcmp(pays[i].method, "Card") == 0) { card++; cardAmt += pays[i].amount; }
        else { mobile++; mobAmt += pays[i].amount; }
    }
    printf("\n  Cash   : %d payment(s)  %.2f\n", cash, cashAmt);
    printf("  Card   : %d payment(s)  %.2f\n", card, cardAmt);
    printf("  Mobile : %d payment(s)  %.2f\n", mobile, mobAmt);
    printf("  -----------------------------------\n");
    printf("  TOTAL COLLECTED : %.2f  (%d payments)\n", total, payCount);
}

void viewAllBills(void) {
    int i;
    printHeader("ALL BILLS");
    if (billCount == 0) { printf("  No bills generated yet.\n"); return; }
    printBillHeader();
    for (i = 0; i < billCount; i++) printBillRow(&bills[i]);
}


int accountantDashboard(int uidx) {
    int accId = users[uidx].id;
    const char *items[5] = {
        "Generate Patient Bill", "Receive Payment", "View Due Payments",
        "Generate Payment Report", "View All Bills"
    };
    while (1) {
        switch (dashboardChoice("ACCOUNTANT DASHBOARD", uidx, items, 5)) {
            case 1: generateBill();           pauseScreen(); break;
            case 2: receivePayment(accId);    pauseScreen(); break;
            case 3: viewDuePayments();        pauseScreen(); break;
            case 4: paymentReport();          pauseScreen(); break;
            case 5: viewAllBills();           pauseScreen(); break;
            case 6: return ACT_BACK;
            case 7: return ACT_LOGOUT;
            case 0: return ACT_EXIT;
        }
    }
}
