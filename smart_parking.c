/*
 * Project 14: Smart Parking and Vehicle Management System
 * Name    : Sakthi Eswaran S
 * Roll No : 317
 * College : KPRIET, Coimbatore
 *
 * C concepts used:
 *  Arrays, Functions, Pointers, Structures, Union,
 *  File pointers, Storage classes (static, register, auto, extern)
 */

#include <stdio.h>
#include <string.h>

#define MAX_SLOTS   10
#define MAX_RECORDS 100

/* ---------- Shared parking settings (extern is used inside functions) ---------- */
int RATE_TWO_WHEELER  = 10;   /* Rs per hour */
int RATE_FOUR_WHEELER = 20;   /* Rs per hour */

/* ---------- Union: alternative vehicle identification ---------- */
union VehicleID {
    char regNo[20];   /* registration number, e.g. TN37AB1234 */
    int  passId;      /* parking pass ID */
};

/* ---------- Structures ---------- */
struct Vehicle {
    char owner[30];
    int  type;              /* 2 = two wheeler, 4 = four wheeler */
    int  idType;            /* 1 = registration number, 2 = parking pass ID */
    union VehicleID id;
};

struct ParkingSlot {
    int slotNo;
    int occupied;           /* 0 = vacant, 1 = occupied */
    int recordIndex;        /* index of active entry in records[] */
};

struct ParkingRecord {
    struct Vehicle vehicle;
    int slotNo;
    int entryHour, entryMin;
    int exitHour, exitMin;
    float fee;
    int active;             /* 1 = still parked, 0 = exited */
};

/* ---------- Arrays ---------- */
struct ParkingSlot   slots[MAX_SLOTS];
struct ParkingRecord records[MAX_RECORDS];
int recordCount = 0;

/* ---------- Function prototypes ---------- */
void initSlots(struct ParkingSlot *s);
int  allocateSlot(struct ParkingSlot *s);
void vehicleEntry(struct ParkingSlot *s, struct ParkingRecord *r);
void vehicleExit(struct ParkingSlot *s, struct ParkingRecord *r);
float calculateParkingFee(struct ParkingRecord *r);
void showVacantSlots(struct ParkingSlot *s);
void generateReport(struct ParkingRecord *r);
void printVehicleID(struct Vehicle *v);

/* ---------- Initialise all slots as vacant ---------- */
void initSlots(struct ParkingSlot *s)
{
    int i;
    for (i = 0; i < MAX_SLOTS; i++) {
        (s + i)->slotNo = i + 1;
        (s + i)->occupied = 0;
        (s + i)->recordIndex = -1;
    }
}

/* ---------- Find first free slot (register used for searching) ---------- */
int allocateSlot(struct ParkingSlot *s)
{
    register int i;
    for (i = 0; i < MAX_SLOTS; i++) {
        if ((s + i)->occupied == 0)
            return i;           /* index of free slot */
    }
    return -1;                  /* parking full */
}

/* ---------- Print vehicle id based on union type ---------- */
void printVehicleID(struct Vehicle *v)
{
    if (v->idType == 1)
        printf("%s", v->id.regNo);
    else
        printf("PASS-%d", v->id.passId);
}

/* ---------- Vehicle entry ---------- */
void vehicleEntry(struct ParkingSlot *s, struct ParkingRecord *r)
{
    static int totalParked = 0;     /* static: total vehicles parked so far */
    int idx, choice;
    struct ParkingRecord *rec;
    FILE *fp;

    if (recordCount >= MAX_RECORDS) {
        printf("Record storage full!\n");
        return;
    }

    idx = allocateSlot(s);
    if (idx == -1) {
        printf("\nSorry, parking is FULL.\n");
        return;
    }

    rec = r + recordCount;

    printf("\nEnter owner name: ");
    scanf(" %29[^\n]", rec->vehicle.owner);

    printf("Vehicle type (2 = Two wheeler, 4 = Four wheeler): ");
    scanf("%d", &rec->vehicle.type);
    if (rec->vehicle.type != 2 && rec->vehicle.type != 4) {
        printf("Invalid vehicle type!\n");
        return;
    }

    printf("Identification (1 = Registration number, 2 = Parking pass ID): ");
    scanf("%d", &choice);
    rec->vehicle.idType = choice;
    if (choice == 1) {
        printf("Enter registration number: ");
        scanf("%19s", rec->vehicle.id.regNo);
    } else if (choice == 2) {
        printf("Enter parking pass ID: ");
        scanf("%d", &rec->vehicle.id.passId);
    } else {
        printf("Invalid choice!\n");
        return;
    }

    printf("Entry time (HH MM, 24-hour format): ");
    scanf("%d %d", &rec->entryHour, &rec->entryMin);

    rec->slotNo = (s + idx)->slotNo;
    rec->active = 1;
    rec->fee = 0;

    (s + idx)->occupied = 1;
    (s + idx)->recordIndex = recordCount;
    recordCount++;
    totalParked++;

    /* store entry record in file */
    fp = fopen("entry.txt", "a");
    if (fp != NULL) {
        fprintf(fp, "Owner:%s | Type:%d-wheeler | ID:", rec->vehicle.owner, rec->vehicle.type);
        if (rec->vehicle.idType == 1)
            fprintf(fp, "%s", rec->vehicle.id.regNo);
        else
            fprintf(fp, "PASS-%d", rec->vehicle.id.passId);
        fprintf(fp, " | Slot:%d | Entry:%02d:%02d\n", rec->slotNo, rec->entryHour, rec->entryMin);
        fclose(fp);
    }

    printf("\nVehicle parked successfully in Slot %d\n", rec->slotNo);
    printf("Total vehicles parked so far: %d\n", totalParked);
}

/* ---------- Fee calculation (auto variables) ---------- */
float calculateParkingFee(struct ParkingRecord *r)
{
    extern int RATE_TWO_WHEELER;    /* extern: shared parking settings */
    extern int RATE_FOUR_WHEELER;

    auto int entryTotal, exitTotal, minutes, hours;
    auto float fee;

    entryTotal = r->entryHour * 60 + r->entryMin;
    exitTotal  = r->exitHour * 60 + r->exitMin;
    minutes = exitTotal - entryTotal;
    if (minutes < 0)
        minutes += 24 * 60;         /* parked past midnight */

    hours = minutes / 60;
    if (minutes % 60 != 0)
        hours++;                    /* round up to next hour */
    if (hours == 0)
        hours = 1;                  /* minimum 1 hour */

    if (r->vehicle.type == 2)
        fee = (float)(hours * RATE_TWO_WHEELER);
    else
        fee = (float)(hours * RATE_FOUR_WHEELER);

    return fee;
}

/* ---------- Vehicle exit ---------- */
void vehicleExit(struct ParkingSlot *s, struct ParkingRecord *r)
{
    int slotNo, idx, rIdx;
    struct ParkingRecord *rec;
    FILE *fp;

    printf("\nEnter slot number of the vehicle leaving: ");
    scanf("%d", &slotNo);

    if (slotNo < 1 || slotNo > MAX_SLOTS || (s + slotNo - 1)->occupied == 0) {
        printf("No vehicle parked in that slot!\n");
        return;
    }

    idx = slotNo - 1;
    rIdx = (s + idx)->recordIndex;
    rec = r + rIdx;

    printf("Exit time (HH MM, 24-hour format): ");
    scanf("%d %d", &rec->exitHour, &rec->exitMin);

    rec->fee = calculateParkingFee(rec);
    rec->active = 0;
    (s + idx)->occupied = 0;
    (s + idx)->recordIndex = -1;

    /* store exit record */
    fp = fopen("exit.txt", "a");
    if (fp != NULL) {
        fprintf(fp, "Owner:%s | Slot:%d | Exit:%02d:%02d\n",
                rec->vehicle.owner, rec->slotNo, rec->exitHour, rec->exitMin);
        fclose(fp);
    }

    /* store payment record */
    fp = fopen("payment.txt", "a");
    if (fp != NULL) {
        fprintf(fp, "Owner:%s | Slot:%d | Fee paid: Rs %.2f\n",
                rec->vehicle.owner, rec->slotNo, rec->fee);
        fclose(fp);
    }

    printf("\n----- PARKING BILL -----\n");
    printf("Owner   : %s\n", rec->vehicle.owner);
    printf("Vehicle : ");
    printVehicleID(&rec->vehicle);
    printf("\nSlot    : %d\n", rec->slotNo);
    printf("Entry   : %02d:%02d\n", rec->entryHour, rec->entryMin);
    printf("Exit    : %02d:%02d\n", rec->exitHour, rec->exitMin);
    printf("Fee     : Rs %.2f\n", rec->fee);
    printf("------------------------\n");
}

/* ---------- Show vacant slots ---------- */
void showVacantSlots(struct ParkingSlot *s)
{
    int i, vacant = 0;

    printf("\n--- Slot Status ---\n");
    for (i = 0; i < MAX_SLOTS; i++) {
        printf("Slot %2d : %s\n", (s + i)->slotNo,
               (s + i)->occupied ? "Occupied" : "Vacant");
        if (!(s + i)->occupied)
            vacant++;
    }
    printf("Vacant slots: %d / %d\n", vacant, MAX_SLOTS);
}

/* ---------- Entry / exit report ---------- */
void generateReport(struct ParkingRecord *r)
{
    int i;
    float total = 0;

    if (recordCount == 0) {
        printf("\nNo records yet.\n");
        return;
    }

    printf("\n================ VEHICLE ENTRY / EXIT REPORT ================\n");
    printf("%-3s %-12s %-14s %-5s %-6s %-6s %-8s %-8s\n",
           "No", "Owner", "Vehicle ID", "Type", "Slot", "Entry", "Exit", "Fee");

    for (i = 0; i < recordCount; i++) {
        printf("%-3d %-12s ", i + 1, (r + i)->vehicle.owner);
        if ((r + i)->vehicle.idType == 1)
            printf("%-14s ", (r + i)->vehicle.id.regNo);
        else
            printf("PASS-%-9d ", (r + i)->vehicle.id.passId);
        printf("%-5d %-6d %02d:%02d  ", (r + i)->vehicle.type, (r + i)->slotNo,
               (r + i)->entryHour, (r + i)->entryMin);

        if ((r + i)->active)
            printf("%-8s %-8s\n", "Parked", "-");
        else {
            printf("%02d:%02d    Rs %.2f\n", (r + i)->exitHour, (r + i)->exitMin, (r + i)->fee);
            total += (r + i)->fee;
        }
    }
    printf("Total collection: Rs %.2f\n", total);
    printf("=============================================================\n");
}

/* ---------- main ---------- */
int main(void)
{
    int choice;

    initSlots(slots);

    printf("=====================================================\n");
    printf("   SMART PARKING AND VEHICLE MANAGEMENT SYSTEM\n");
    printf("=====================================================\n");
    printf("Rates: Two wheeler Rs %d/hr, Four wheeler Rs %d/hr\n",
           RATE_TWO_WHEELER, RATE_FOUR_WHEELER);

    do {
        printf("\n1. Vehicle Entry\n");
        printf("2. Vehicle Exit\n");
        printf("3. Show Vacant Slots\n");
        printf("4. Generate Report\n");
        printf("5. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: vehicleEntry(slots, records); break;
            case 2: vehicleExit(slots, records);  break;
            case 3: showVacantSlots(slots);       break;
            case 4: generateReport(records);      break;
            case 5: printf("\nThank you! Visit again.\n"); break;
            default: printf("\nInvalid choice, try again.\n");
        }
    } while (choice != 5);

    return 0;
}
