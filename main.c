
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <ctype.h>

#define TOTAL_SLOTS 10
#define PLATE_SIZE 20
#define INPUT_SIZE 100

/* Vehicle categories */
typedef enum
{
    BIKE = 1,
    CAR = 2,
    TRUCK = 3
} VehicleType;

/* Vehicle node */
typedef struct Vehicle
{
    char plate_number[PLATE_SIZE];
    VehicleType type;
    time_t entry_time;
    int ticket_id;
    struct Vehicle *next;
} Vehicle;

/* Parking slot structure */
typedef struct
{
    int slot_id;
    VehicleType category;
    int is_occupied;
    Vehicle *parked_vehicle;
} ParkingSlot;

/* Waiting queue structure */
typedef struct
{
    Vehicle *front;
    Vehicle *rear;
    int count;
} Queue;

/* Global variables */
ParkingSlot slots[TOTAL_SLOTS];
Queue waiting_queue = {NULL, NULL, 0};

int next_ticket_id = 1001;

/* Function declarations */
const char *get_type_name(VehicleType type);
double get_rate(VehicleType type);
int read_integer(const char *message, int *value);
int read_plate(char plate[]);
void initialize_slots(void);
int find_available_slot(VehicleType type);
int vehicle_exists(const char plate[]);
void park_vehicle(Vehicle *vehicle, int index);
void enqueue(Vehicle *vehicle);
Vehicle *dequeue(VehicleType type);
void vehicle_entry(void);
void vehicle_exit(void);
void display_status(void);
void print_time(time_t value, char output[], size_t size);
void cleanup(void);

/* Get vehicle category */
const char *get_type_name(VehicleType type)
{
    switch (type)
    {
        case BIKE:
            return "BIKE";

        case CAR:
            return "CAR";

        case TRUCK:
            return "TRUCK";

        default:
            return "UNKNOWN";
    }
}

/* Get hourly parking rate */
double get_rate(VehicleType type)
{
    switch (type)
    {
        case BIKE:
            return 2.0;

        case CAR:
            return 5.0;

        case TRUCK:
            return 10.0;

        default:
            return 0.0;
    }
}

/* Safe integer input */
int read_integer(const char *message, int *value)
{
    char input[INPUT_SIZE];
    char *end;
    long number;

    printf("%s", message);

    if (fgets(input, sizeof(input), stdin) == NULL)
        return 0;

    if (strchr(input, '\n') == NULL && !feof(stdin))
    {
        int ch;

        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return -1;
    }

    number = strtol(input, &end, 10);

    if (end == input)
        return -1;

    while (isspace((unsigned char)*end))
        end++;

    if (*end != '\0')
        return -1;

    if (number < INT_MIN || number > INT_MAX)
        return -1;

    *value = (int)number;

    return 1;
}

/* Safe vehicle plate input */
int read_plate(char plate[])
{
    char input[INPUT_SIZE];
    size_t length;
    size_t i;

    printf("Enter vehicle plate number: ");

    if (fgets(input, sizeof(input), stdin) == NULL)
        return 0;

    if (strchr(input, '\n') == NULL && !feof(stdin))
    {
        int ch;

        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        printf("Plate number is too long.\n");
        return -1;
    }

    length = strcspn(input, "\n");
    input[length] = '\0';

    if (length == 0 || length >= PLATE_SIZE)
    {
        printf("Invalid plate number length.\n");
        return -1;
    }

    for (i = 0; i < length; i++)
    {
        if (isspace((unsigned char)input[i]))
        {
            printf("Plate number cannot contain spaces.\n");
            return -1;
        }
    }

    strcpy(plate, input);

    return 1;
}

/* Initialize parking slots */
void initialize_slots(void)
{
    int i;

    for (i = 0; i < TOTAL_SLOTS; i++)
    {
        slots[i].slot_id = i + 1;
        slots[i].is_occupied = 0;
        slots[i].parked_vehicle = NULL;

        if (i < 4)
            slots[i].category = BIKE;

        else if (i < 8)
            slots[i].category = CAR;

        else
            slots[i].category = TRUCK;
    }
}

/* Find available slot of matching category */
int find_available_slot(VehicleType type)
{
    int i;

    for (i = 0; i < TOTAL_SLOTS; i++)
    {
        if (slots[i].category == type &&
            slots[i].is_occupied == 0)
        {
            return i;
        }
    }

    return -1;
}

/* Check duplicate vehicle registration */
int vehicle_exists(const char plate[])
{
    int i;
    Vehicle *temp;

    for (i = 0; i < TOTAL_SLOTS; i++)
    {
        if (slots[i].is_occupied)
        {
            if (strcmp(
                slots[i].parked_vehicle->plate_number,
                plate) == 0)
            {
                return 1;
            }
        }
    }

    temp = waiting_queue.front;

    while (temp != NULL)
    {
        if (strcmp(temp->plate_number, plate) == 0)
            return 1;

        temp = temp->next;
    }

    return 0;
}

/* Print formatted timestamp */
void print_time(time_t value, char output[], size_t size)
{
    struct tm *time_info;

    time_info = localtime(&value);

    if (time_info == NULL ||
        strftime(output, size,
                 "%d-%m-%Y %H:%M:%S",
                 time_info) == 0)
    {
        snprintf(output, size, "Unavailable");
    }
}

/* Allocate vehicle to parking slot */
void park_vehicle(Vehicle *vehicle, int index)
{
    char time_text[30];

    if (next_ticket_id == INT_MAX)
    {
        printf("Ticket ID limit reached.\n");
        free(vehicle);
        return;
    }

    vehicle->ticket_id = next_ticket_id++;
    vehicle->entry_time = time(NULL);
    vehicle->next = NULL;

    slots[index].parked_vehicle = vehicle;
    slots[index].is_occupied = 1;

    print_time(vehicle->entry_time,
               time_text, sizeof(time_text));

    printf("\n");
    printf("========================================\n");
    printf("           PARKING TICKET\n");
    printf("========================================\n");

    printf("Ticket ID    : %d\n", vehicle->ticket_id);
    printf("Plate Number : %s\n", vehicle->plate_number);
    printf("Vehicle Type : %s\n",
           get_type_name(vehicle->type));
    printf("Slot Number  : %d\n",
           slots[index].slot_id);
    printf("Entry Time   : %s\n", time_text);
    printf("Hourly Rate  : $%.2f\n",
           get_rate(vehicle->type));

    printf("========================================\n");
}

/* Insert vehicle into FIFO waiting queue */
void enqueue(Vehicle *vehicle)
{
    vehicle->next = NULL;

    if (waiting_queue.rear == NULL)
    {
        waiting_queue.front = vehicle;
        waiting_queue.rear = vehicle;
    }
    else
    {
        waiting_queue.rear->next = vehicle;
        waiting_queue.rear = vehicle;
    }

    waiting_queue.count++;
}

/* Remove earliest waiting vehicle of given category */
Vehicle *dequeue(VehicleType type)
{
    Vehicle *current = waiting_queue.front;
    Vehicle *previous = NULL;

    while (current != NULL && current->type != type)
    {
        previous = current;
        current = current->next;
    }

    if (current == NULL)
        return NULL;

    if (previous == NULL)
    {
        waiting_queue.front = current->next;
    }
    else
    {
        previous->next = current->next;
    }

    if (waiting_queue.rear == current)
    {
        waiting_queue.rear = previous;
    }

    current->next = NULL;
    waiting_queue.count--;

    return current;
}

/* Vehicle entry operation */
void vehicle_entry(void)
{
    char plate[PLATE_SIZE];
    int type;
    int index;
    int result;

    Vehicle *vehicle;

    printf("\n========== VEHICLE ENTRY ==========\n");

    result = read_plate(plate);

    if (result == 0)
    {
        printf("Input ended.\n");
        return;
    }

    if (result == -1)
        return;

    if (vehicle_exists(plate))
    {
        printf("Vehicle already parked or waiting!\n");
        return;
    }

    printf("\n1. Bike\n");
    printf("2. Car\n");
    printf("3. Truck\n");

    result = read_integer("Select vehicle type: ", &type);

    if (result == 0)
    {
        printf("Input ended.\n");
        return;
    }

    if (result == -1 || type < BIKE || type > TRUCK)
    {
        printf("Invalid vehicle type!\n");
        return;
    }

    vehicle = malloc(sizeof(Vehicle));

    if (vehicle == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    strcpy(vehicle->plate_number, plate);

    vehicle->type = (VehicleType)type;
    vehicle->entry_time = 0;
    vehicle->ticket_id = 0;
    vehicle->next = NULL;

    index = find_available_slot(vehicle->type);

    if (index != -1)
    {
        park_vehicle(vehicle, index);
    }
    else
    {
        enqueue(vehicle);

        printf("\nParking full for %s!\n",
               get_type_name(vehicle->type));

        printf("Vehicle added to waiting queue.\n");

        printf("Queue Position: %d\n",
               waiting_queue.count);
    }
}

/* Vehicle exit and billing */
void vehicle_exit(void)
{
    int ticket;
    int i;
    int index = -1;

    Vehicle *vehicle;
    Vehicle *next_vehicle;

    time_t exit_time;

    double duration;
    double amount;

    long long seconds;
    long long hours;

    char entry_text[30];
    char exit_text[30];

    printf("\n========== VEHICLE EXIT ==========\n");

    if (read_integer("Enter ticket ID: ", &ticket) != 1)
    {
        printf("Invalid ticket input!\n");
        return;
    }

    for (i = 0; i < TOTAL_SLOTS; i++)
    {
        if (slots[i].is_occupied &&
            slots[i].parked_vehicle->ticket_id == ticket)
        {
            index = i;
            break;
        }
    }

    if (index == -1)
    {
        printf("Invalid or inactive ticket ID!\n");
        return;
    }

    vehicle = slots[index].parked_vehicle;

    exit_time = time(NULL);

    duration = difftime(exit_time, vehicle->entry_time);

    if (duration < 0)
        duration = 0;

    seconds = (long long)duration;

    /* Round up to the next full hour */
    hours = seconds / 3600;

    if (seconds % 3600 != 0)
        hours++;

    /* Minimum one hour */
    if (hours < 1)
        hours = 1;

    amount = hours * get_rate(vehicle->type);

    print_time(vehicle->entry_time,
               entry_text, sizeof(entry_text));

    print_time(exit_time,
               exit_text, sizeof(exit_text));

    printf("\n");
    printf("========================================\n");
    printf("             EXIT RECEIPT\n");
    printf("========================================\n");

    printf("Ticket ID      : %d\n", vehicle->ticket_id);
    printf("Plate Number   : %s\n", vehicle->plate_number);

    printf("Vehicle Type   : %s\n",
           get_type_name(vehicle->type));

    printf("Slot Number    : %d\n",
           slots[index].slot_id);

    printf("Entry Time     : %s\n", entry_text);
    printf("Exit Time      : %s\n", exit_text);

    printf("Duration       : %lld seconds\n", seconds);
    printf("Billable Hours : %lld\n", hours);

    printf("Hourly Rate    : $%.2f\n",
           get_rate(vehicle->type));

    printf("----------------------------------------\n");

    printf("TOTAL AMOUNT   : $%.2f\n", amount);

    printf("========================================\n");

    /* Vacate slot */
    slots[index].parked_vehicle = NULL;
    slots[index].is_occupied = 0;

    free(vehicle);

    printf("\nSlot %d is now vacant.\n",
           slots[index].slot_id);

    /* Automatically assign waiting vehicle */
    next_vehicle = dequeue(slots[index].category);

    if (next_vehicle != NULL)
    {
        printf("\nAssigning slot to next waiting %s...\n",
               get_type_name(next_vehicle->type));

        park_vehicle(next_vehicle, index);
    }
    else
    {
        printf("No waiting vehicle for this category.\n");
    }
}

/* Display parking status */
void display_status(void)
{
    int i;
    int occupied = 0;
    int position = 1;

    Vehicle *temp;

    printf("\n");
    printf("============================================================\n");
    printf("                  PARKING LOT STATUS\n");
    printf("============================================================\n");

    printf("%-8s %-10s %-12s %-15s %-10s\n",
           "SLOT",
           "TYPE",
           "STATUS",
           "PLATE",
           "TICKET");

    for (i = 0; i < TOTAL_SLOTS; i++)
    {
        printf("%-8d %-10s ",
               slots[i].slot_id,
               get_type_name(slots[i].category));

        if (slots[i].is_occupied)
        {
            temp = slots[i].parked_vehicle;

            printf("%-12s %-15s %-10d\n",
                   "Occupied",
                   temp->plate_number,
                   temp->ticket_id);

            occupied++;
        }
        else
        {
            printf("%-12s %-15s %-10s\n",
                   "Available",
                   "-",
                   "-");
        }
    }

    printf("\nTotal Slots     : %d\n", TOTAL_SLOTS);
    printf("Occupied Slots  : %d\n", occupied);
    printf("Available Slots : %d\n",
           TOTAL_SLOTS - occupied);

    printf("\n");
    printf("=============== WAITING QUEUE ===============\n");

    temp = waiting_queue.front;

    if (temp == NULL)
    {
        printf("No vehicles waiting.\n");
    }

    while (temp != NULL)
    {
        printf("%d. Plate: %-15s Type: %s\n",
               position,
               temp->plate_number,
               get_type_name(temp->type));

        position++;

        temp = temp->next;
    }

    printf("Waiting Vehicles: %d\n",
           waiting_queue.count);

    printf("=============================================\n");
}

/* Free all dynamically allocated memory */
void cleanup(void)
{
    int i;

    Vehicle *current;
    Vehicle *next;

    /* Free parked vehicles */
    for (i = 0; i < TOTAL_SLOTS; i++)
    {
        if (slots[i].parked_vehicle != NULL)
        {
            free(slots[i].parked_vehicle);

            slots[i].parked_vehicle = NULL;
        }
    }

    /* Free waiting queue */
    current = waiting_queue.front;

    while (current != NULL)
    {
        next = current->next;

        free(current);

        current = next;
    }

    waiting_queue.front = NULL;
    waiting_queue.rear = NULL;
    waiting_queue.count = 0;
}

/* Main function */
int main(void)
{
    int choice;
    int result;

    initialize_slots();

    printf("\n");
    printf("========================================\n");
    printf("      PARKING LOT MANAGEMENT SYSTEM\n");
    printf("========================================\n");

    do
    {
        printf("\n");
        printf("1. Vehicle Entry\n");
        printf("2. Vehicle Exit\n");
        printf("3. Display Parking Status\n");
        printf("4. Exit Program\n");

        printf("----------------------------------------\n");

        result = read_integer("Enter your choice: ", &choice);

        if (result == 0)
        {
            printf("\nInput closed. Cleaning up...\n");
            cleanup();
            break;
        }

        if (result == -1)
        {
            printf("Invalid input! Enter a number.\n");
            continue;
        }

        switch (choice)
        {
            case 1:
                vehicle_entry();
                break;

            case 2:
                vehicle_exit();
                break;

            case 3:
                display_status();
                break;

            case 4:
                cleanup();

                printf("\nProgram terminated successfully.\n");
                printf("Thank you!\n");
                break;

            default:
                printf("Invalid choice! Select 1 to 4.\n");
        }

    } while (choice != 4);

    return 0;
}
