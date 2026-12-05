/*
 * ============================================================
 *   hospital.h - shared header for all modules
 *   HOSPITAL MANAGEMENT SYSTEM (C Language, Console, CSV)
 *
 *   Fixed Admin -> Email: abir@gmail.com   Password: Abir1234@
 *
 *   Every .c file includes this header. It holds:
 *     - constants, structures
 *     - extern declarations of the global arrays
 *     - function prototypes (grouped by module)
 * ============================================================
 */

#ifndef HOSPITAL_H
#define HOSPITAL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
    #include <conio.h>          /* getch() for hidden password */
    #include <direct.h>         /* _getcwd() */
#else
    #include <termios.h>        /* hide typing on Linux / Mac */
    #include <unistd.h>         /* also getcwd() */
#endif

/* ---------------- CONSTANTS ---------------- */
#define MAX_USERS     300
#define MAX_PATIENTS  500
#define MAX_APPTS     1000
#define MAX_PRES      1000
#define MAX_BILLS     1000
#define MAX_PAYS      2000
#define LINE_SIZE     2048

#define USERS_FILE    "users.csv"
#define PATIENTS_FILE "patients.csv"
#define APPTS_FILE    "appointments.csv"
#define PRES_FILE     "prescriptions.csv"
#define BILLS_FILE    "bills.csv"
#define PAYS_FILE     "payments.csv"

#define ADMIN_EMAIL   "abir@gmail.com"
#define ADMIN_PASS    "Abir1234@"

/* roles */
#define ROLE_ADMIN        1
#define ROLE_RECEPTIONIST 2
#define ROLE_DOCTOR       3
#define ROLE_ACCOUNTANT   4
#define ROLE_PATIENT      5

/* account status */
#define STATUS_PENDING     0
#define STATUS_ACTIVE      1
#define STATUS_REJECTED    2
#define STATUS_BLOCKED     3
#define STATUS_DEACTIVATED 4

/* what a dashboard tells main() to do when it closes */
#define ACT_BACK   1
#define ACT_LOGOUT 2
#define ACT_EXIT   3

/* ---------------- STRUCTURES ---------------- */
typedef struct {
    int  id;
    char name[51];
    char email[61];
    char phone[12];
    char passHash[17];      /* password is NEVER stored as plain text */
    int  role;
    int  status;
    char answerHash[17];    /* hashed answer of the security question */
    int  question;          /* which security question (1-3) */
    int  patientId;         /* only for Patient accounts (link to patients.csv) */
} User;

typedef struct {
    int  id;
    char name[51];
    int  age;
    char gender[2];
    char phone[12];
    char address[81];
    char problem[101];
    char diagnosis[201];
    char record[301];       /* medical record notes */
} Patient;

typedef struct {
    int  id;
    int  patientId;
    int  doctorId;
    char date[12];          /* DD-MM-YYYY */
    int  serial;
    char status[12];        /* Booked / Done / Cancelled */
} Appointment;

typedef struct {
    int  id;
    int  patientId;
    int  doctorId;
    char date[12];
    char medicines[301];
    char advice[301];
} Prescription;

typedef struct {
    int    id;
    int    patientId;
    char   description[101];
    double total;
    double paid;
    double due;
    char   status[10];      /* Unpaid / Partial / Paid */
    char   date[12];
} Bill;

typedef struct {
    int    id;
    int    billId;
    int    patientId;
    double amount;
    char   method[12];
    char   date[12];
    int    receivedBy;      /* accountant's user id */
} Payment;

/* ---------------- GLOBAL DATA (defined in filehandler.c) ---------------- */
extern User         users[MAX_USERS];       extern int userCount;
extern Patient      patients[MAX_PATIENTS]; extern int patientCount;
extern Appointment  appts[MAX_APPTS];       extern int apptCount;
extern Prescription pres[MAX_PRES];         extern int presCount;
extern Bill         bills[MAX_BILLS];       extern int billCount;
extern Payment      pays[MAX_PAYS];         extern int payCount;

/* ---------------- utils.c - input, hashing, validation, printing ---------------- */
void safeCopy(char *dest, const char *src, size_t size);
void removeNewline(char *s);
void trim(char *s);
void toLowerStr(char *s);
int containsIgnoreCase(const char *text, const char *word);
void clearScreen(void);
void printHeader(const char *title);
void pauseScreen(void);
void readLine(const char *prompt, char *buf, int size);
void readRequired(const char *prompt, char *buf, int size);
int readInt(const char *prompt, int min, int max);
double readMoney(const char *prompt, double max);
void readPassword(const char *prompt, char *buf, int size);
void hashText(const char *text, const char *salt, char *out);
const char *roleName(int role);
const char *statusName(int status);
int isValidName(const char *s);
int isValidEmail(const char *email);
int isValidPhone(const char *phone);
const char *passwordProblem(const char *pw);
int isLeapYear(int y);
int isValidDate(const char *d);
int dateToNumber(const char *d);
void getToday(char *out);
void readDate(const char *prompt, char *out, int allowPast);
void printUserHeader(void);
void printUserRow(const User *u);
void printPatientHeader(void);
void printPatientRow(const Patient *p);
void printPatientDetails(const Patient *p);
void printAppointmentHeader(void);
void printAppointmentRow(const Appointment *a);
void printBillHeader(void);
void printBillRow(const Bill *b);
int dashboardChoice(const char *title, int uidx, const char *items[], int n);
void printDataFolder(void);

/* ---------------- filehandler.c - CSV load/save and lookups ---------------- */
int splitLine(char *line, char *fields[], int maxFields);
FILE *openTemp(const char *name);
int commitSave(FILE *fp, const char *name);
void loadUsers(void);
int saveUsers(void);
void loadPatients(void);
int savePatients(void);
void loadAppointments(void);
int saveAppointments(void);
void loadPrescriptions(void);
int savePrescriptions(void);
void loadBills(void);
int saveBills(void);
void loadPayments(void);
int savePayments(void);
void loadAll(void);
void saveAll(void);
int findUser(int id);
int findPatient(int id);
int findAppointment(int id);
int findBill(int id);
int emailExists(const char *email);
const char *getUserName(int id);
const char *getPatientName(int id);
int nextUserId(void);
int nextPatientId(void);
int nextApptId(void);
int nextPresId(void);
int nextBillId(void);
int nextPayId(void);

/* ---------------- auth.c - register / login / forgot password ---------------- */
void seedAdmin(void);
void askNewPassword(char *pass, int size);
const char *questionText(int q);
void registerUser(void);
int findUserByLogin(const char *text);
int loginUser(void);
void forgotPassword(void);

/* ---------------- admin.c ---------------- */
void approveRejectUsers(void);
void viewAllPatients(void);
void listStaff(void);
void manageStaff(void);
void hospitalReports(void);
void blockAccounts(void);
int adminDashboard(int uidx);

/* ---------------- receptionist.c ---------------- */
int askGender(char *out);
void registerPatient(void);
void updatePatient(void);
void searchPatient(void);
int chooseDoctor(void);
void bookAppointment(void);
void manageSerial(void);
int receptionistDashboard(int uidx);

/* ---------------- doctor.c ---------------- */
int doctorHasPatient(int doctorId, int patientId);
int askMyPatient(int doctorId);
void doctorViewPatients(int docId);
void doctorCheckPatient(int docId);
void doctorDiagnosis(int docId);
void doctorPrescription(int docId);
void doctorUpdateRecord(int docId);
int doctorDashboard(int uidx);

/* ---------------- accountant.c ---------------- */
void generateBill(void);
void receivePayment(int accId);
void viewDuePayments(void);
void paymentReport(void);
void viewAllBills(void);
int accountantDashboard(int uidx);

/* ---------------- patient.c ---------------- */
void patientMyInfo(int uidx);
void patientMyAppointments(int uidx);
void patientMyPrescriptions(int uidx);
void patientMyBills(int uidx);
void patientMyPayments(int uidx);
int patientDashboard(int uidx);

/* ---------------- main.c ---------------- */
int runDashboard(int uidx);

#endif
