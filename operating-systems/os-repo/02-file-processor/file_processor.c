// This porgram is by Zahra Alsulaimawi
//The program can do the following..
//Reads directory entries
//Finds a file in the current directory based on user specified criteria
//Reads and processes the data in the chosen file
//Creates a directory
//Creates new files in the newly created directory and writes processed data to these files
//creadit: w3schools and geekforgeek


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h> // reading directory entry
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h> // access function
#include <time.h>

void createDirectory(char *directoryName) { // creating directory
    srand(time(0)); //random number generator
    int random_num = rand() % 100000; // generates number from 0 to 99999

    char onid[10]; //gets users onid
    printf("Enter your onid: ");
    scanf("%s", onid);

    sprintf(directoryName, "%s.movies.%d", onid, random_num); //creats the directory name w/ format your_onid.movies.random_number

    int result = mkdir(directoryName, 0750); //making the directory & setting permissions to 0750 is

    if (result == 0) {
        printf("Directory created: %s\n", directoryName);
    } else {
        perror("Error creating directory");
    }
}

void processFile(const char *filePath) { 
    FILE *file = fopen(filePath, "r"); //pointer to file

    if (file == NULL) { //if file not found, error will appear
        perror("Unble to opne file");
        return;
    }

    char line[512];
    char directoryName[4096];

    createDirectory(directoryName); //making directory

    while (fgets(line, sizeof(line), file)) {
        char title[256];
        int year;
        char languages[256];
        float rating;

        if (sscanf(line, "%[^,],%d,%[^,],%f", title, &year, languages, &rating) == 4) { //scaning each line for title,year,language and rating
            char yearFilePath[4096]; 
            snprintf(yearFilePath, sizeof(yearFilePath), "%s/%d.txt", directoryName, year);

            FILE *yearFile = fopen(yearFilePath, "a"); //pointier to file a
            if (yearFile == NULL) { //check if file exists
                perror("Unble to open year file"); //error if not
                continue;
            }
            fprintf(yearFile, "%s\n", title); //print title of movie into file 
            chmod(yearFilePath, 0640); // set permssions for file
            fclose(yearFile); //closing text file
        }
    }
    
    fclose(file); // closing the csv file
}

void findLargestFile(char *filePath, const char *directoryPath) { //finding largest .csv file in the directory
    struct dirent *entry; //pointer to files in directory
    struct stat fileStat; //hold info about file
    DIR *dp = opendir(directoryPath); //pointer to directory
    char largestFileName[4096];
    off_t largestFileSize = 0; //holds the size of the largest file

    if (dp == NULL) {
        perror("Unable to open directory");
        return;
    }

    while ((entry = readdir(dp)) != NULL) { //reads until there are NULL files
        if (strstr(entry->d_name, ".csv") != NULL) { //checks if the file is csv
            char curFilePath[4096];
            snprintf(curFilePath, sizeof(curFilePath), "%s/%s", directoryPath, entry->d_name); //bulding path

            if (stat(curFilePath, &fileStat) == 0 && S_ISREG(fileStat.st_mode)) {//checking to see if this is the biggest file
                if (fileStat.st_size > largestFileSize) { 
                    largestFileSize = fileStat.st_size; //setting the new largest file size
                    strncpy(largestFileName, curFilePath, sizeof(largestFileName)); //storing the name of largest file
                }
            }
        }
    }

    if (strlen(largestFileName) > 0) { //checking to see if file has been found
        strncpy(filePath, largestFileName, 4096); //store name of largest file in filePath
        printf("Largest file: %s (%lld bytes)\n", largestFileName, (long long)largestFileSize);
    }   else {
        printf("No files found in directory %s\n", directoryPath);
    }
    closedir(dp);
}

void findSmallestFile(char *filePath, const char *directoryPath) {
    struct dirent *entry; //pointer to files in directory
    struct stat fileStat;
    DIR *dp = opendir(directoryPath); //directory pointier
    char smallestFileName[4096];
    off_t smallestFileSize = -1;
    
    if (dp ==NULL) { //error if directory not found
        perror("Unble to directory");
        return;
    }

    while ((entry = readdir(dp)) !=NULL) { //reads until there are NULL files
        if (strstr(entry->d_name, ".csv") != NULL) { //checks if the file is csv
            char curFilePath[4096];
            snprintf(curFilePath, sizeof(curFilePath), "%s/%s", directoryPath, entry->d_name);

            if (stat(curFilePath, &fileStat) == 0 && S_ISREG(fileStat.st_mode)) {
                if (fileStat.st_size < smallestFileSize) {
                    smallestFileSize = fileStat.st_size;
                    strncpy(smallestFileName, curFilePath, sizeof(smallestFileName)); //storing the smallest file name
                }
            }
        }
    }
    
    if (strlen(smallestFileName) > 0) { //checking to see if file has been found
        strncpy(filePath, smallestFileName, 4096); //store smallest file into filePath
        printf("Smallest file: %s (%lld bytes)\n", smallestFileName, (long long)smallestFileSize);
    } else {
        printf("No files sound in directory %s\n", directoryPath);
    }
    closedir(dp);
}

void main() {
    int main_choice; //promting user with the first two options
    while(1) {
        printf("1. Select file to process\n2. Exit the program\nEnter a choice 1 or 2> ");
        scanf("%d", &main_choice);

        if (main_choice == 1) {
            while(1) {
                int choice; //prompts user with queations and asks for users to choice
                printf("Which file would you like to run?\n1. Pick largest file\n2. Pick smallest file\n3. Specify the name of a file\nEnter a choice 1, 2, or 3: ");
                scanf("%d", &choice);

                char filePath[4096];

                switch (choice) {
                    case 1: {
                        findLargestFile(filePath, "./"); //finds largest file
                        if (strlen(filePath) > 0) {
                            processFile(filePath);
                        }
                        break;
                    } case 2: {
                        findSmallestFile(filePath, "./"); //finds smallest file
                        if (strlen(filePath) > 0) {
                            processFile(filePath);
                        }
                        break;
                    } case 3: {
                        char fileName[4096];
                        printf("Enter file name (it only reds csv, ex: foo_bar.csv): "); //only looks for csv files
                        scanf("%s", fileName);

                        if (strstr(fileName, ".csv") == fileName + strlen(fileName) - 4) {
                            snprintf(filePath, 4096, "./%s", fileName);
                            if (access(filePath, F_OK) != -1) {
                                processFile(filePath);
                            } else {
                                printf("File %s not found\n", fileName);
                            }
                        } else {
                            printf("Please entr csv file.\n");
                        }
                        break;
                    } default: {
                        printf("Error input. Try again.\n");
                    }
                } if (choice >= 1 && choice <= 3) {
                    break;
                }
            }
        } else if (main_choice == 2) { //if user chooses 2 on the first prompted queation, it will exit the program
            printf("Exiting program\n");
            exit(0);
        } else {
            printf("Invalid choice, try again.\n"); //if user inputs any number that isnt valid, error will appear
        }
    }
}