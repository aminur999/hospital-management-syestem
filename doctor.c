/*
 * doctor.c - Doctor functions + dashboard
 */

#include "hospital.h"

/* ============================================================
 *  7C. DOCTOR FUNCTIONS
 * ============================================================ */

/* does this doctor have a (not cancelled) appointment with the patient? */
int doctorHasPatient(int doctorId, int patientId) {
    int i;
    for (i = 0; i < apptCount; i++) {
        if (appts[i].doctorId == doctorId && appts[i].patientId == patientId &&
            strcmp(appts[i].status, "Cancelled") != 0) return 1;
    }
    return 0;
}

/* asks for a patient id and checks that it is this doctor's patient. returns index or -1 */
int askMyPatient(int doctorId) {
    int id = readInt("Patient ID : ", 1, 999999);
    int idx = findPatient(id);
    if (idx < 0) { printf("  Patient not found.\n"); return -1; }
    if (!doctorHasPatient(doctorId, id)) {
        printf("  This patient has no appointment with you.\n");
        return -1;
    }
    return idx;
}

void doctorViewPatients(int docId) {
    int i, found = 0;
    printHeader("MY PATIENT LIST");
    printf("%-5s %-6s %-20s %-4s %-12s %-6s %-10s\n", "ApID", "PatID", "Name", "Age", "Date", "Serial", "Status");
    printf("--------------------------------------------------------------------------\n");
    for (i = 0; i < apptCount; i++) {
        int pi;
        if (appts[i].doctorId != docId || strcmp(appts[i].status, "Cancelled") == 0) continue;
        pi = findPatient(appts[i].patientId);
        if (pi < 0) continue;
        printf("%-5d %-6d %-20.20s %-4d %-12s %-6d %-10s\n", appts[i].id, patients[pi].id,
               patients[pi].name, patients[pi].age, appts[i].date, appts[i].serial, appts[i].status);
        found = 1;
    }
    if (!found) printf("  No patients have booked an appointment with you yet.\n");
}

void doctorCheckPatient(int docId) {
    int idx, i, found = 0;
    printHeader("CHECK PATIENT INFORMATION");
    idx = askMyPatient(docId);
    if (idx < 0) return;
    printf("\n");
    printPatientDetails(&patients[idx]);

    printf("\n  PRESCRIPTION HISTORY\n");
    for (i = 0; i < presCount; i++) {
        if (pres[i].patientId != patients[idx].id) continue;
        printf("  #%d  %s  (Doctor: %s)\n", pres[i].id, pres[i].date, getUserName(pres[i].doctorId));
        printf("      Medicines: %s\n", pres[i].medicines);
        printf("      Advice   : %s\n", pres[i].advice);
        found = 1;
    }
    if (!found) printf("  No prescriptions yet.\n");
}

void doctorDiagnosis(int docId) {
    int idx;
    char buf[210];
    printHeader("PATIENT DIAGNOSIS");
    idx = askMyPatient(docId);
    if (idx < 0) return;
    printf("\n  Patient   : %s\n", patients[idx].name);
    printf("  Problem   : %s\n", patients[idx].problem);
    printf("  Diagnosis : %s\n\n", patients[idx].diagnosis[0] ? patients[idx].diagnosis : "(not set yet)");
    readRequired("Enter new diagnosis : ", buf, sizeof buf);
    safeCopy(patients[idx].diagnosis, buf, sizeof patients[idx].diagnosis);
    savePatients();
    printf("\n  Diagnosis saved.\n");
}

void doctorPrescription(int docId) {
    int idx;
    Prescription p;
    printHeader("CREATE PRESCRIPTION");
    if (presCount >= MAX_PRES) { printf("  Prescription limit reached.\n"); return; }
    idx = askMyPatient(docId);
    if (idx < 0) return;
    printf("\n  Patient   : %s\n", patients[idx].name);
    printf("  Diagnosis : %s\n\n", patients[idx].diagnosis[0] ? patients[idx].diagnosis : "(not set yet)");

    memset(&p, 0, sizeof p);
    readRequired("Medicines (name, dose, days) : ", p.medicines, sizeof p.medicines);
    readRequired("Advice / instructions        : ", p.advice, sizeof p.advice);
    p.id = nextPresId();
    p.patientId = patients[idx].id;
    p.doctorId = docId;
    getToday(p.date);
    pres[presCount++] = p;
    savePrescriptions();

    printf("\n  ------------- PRESCRIPTION #%d -------------\n", p.id);
    printf("  Date      : %s\n", p.date);
    printf("  Doctor    : %s\n", getUserName(docId));
    printf("  Patient   : %s (ID %d)\n", patients[idx].name, patients[idx].id);
    printf("  Medicines : %s\n", p.medicines);
    printf("  Advice    : %s\n", p.advice);
    printf("  ------------------------------------------\n");
    printf("  Prescription saved.\n");
}

void doctorUpdateRecord(int docId) {
    int idx, choice;
    char note[250], today[12], newRecord[700];
    printHeader("UPDATE MEDICAL RECORD");
    idx = askMyPatient(docId);
    if (idx < 0) return;
    printf("\n  Patient : %s\n", patients[idx].name);
    printf("  Record  : %s\n\n", patients[idx].record[0] ? patients[idx].record : "(no notes yet)");
    printf("  1. Add a new note\n  2. Replace the whole record\n  0. Cancel\n");
    choice = readInt("Choose: ", 0, 2);
    if (choice == 0) return;

    readRequired("Note : ", note, sizeof note);
    getToday(today);
    if (choice == 1 && patients[idx].record[0]) {
        snprintf(newRecord, sizeof newRecord, "%s | [%s] %s", patients[idx].record, today, note);
    } else {
        snprintf(newRecord, sizeof newRecord, "[%s] %s", today, note);
    }
    if (strlen(newRecord) >= sizeof patients[idx].record) {
        printf("  Record is too long. Use option 2 to replace it with a shorter one.\n");
        return;
    }
    safeCopy(patients[idx].record, newRecord, sizeof patients[idx].record);
    savePatients();
    printf("\n  Medical record updated.\n");
}


int doctorDashboard(int uidx) {
    int docId = users[uidx].id;
    const char *items[5] = {
        "View Patient List", "Check Patient Information", "Patient Diagnosis",
        "Create Prescription", "Update Medical Records"
    };
    while (1) {
        switch (dashboardChoice("DOCTOR DASHBOARD", uidx, items, 5)) {
            case 1: doctorViewPatients(docId);  pauseScreen(); break;
            case 2: doctorCheckPatient(docId);  pauseScreen(); break;
            case 3: doctorDiagnosis(docId);     pauseScreen(); break;
            case 4: doctorPrescription(docId);  pauseScreen(); break;
            case 5: doctorUpdateRecord(docId);  pauseScreen(); break;
            case 6: return ACT_BACK;
            case 7: return ACT_LOGOUT;
            case 0: return ACT_EXIT;
        }
    }
}
