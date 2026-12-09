# Batch Buddy

A console-based peer-to-peer help platform for university students, written in C++.
Volunteers (students or teaching assistants) list their skills, and students who need
help are matched with the volunteers whose skills fit their problem.

## Features
- Register as a volunteer or as a help seeker
- Skill-based matching between a problem description and volunteer skills
- Accept, complete, and rate requests (both sides can rate each other)
- Volunteer availability toggle and skill management with undo
- Admin panel with statistics, ratings, and recent activity
- Data saved to text files between runs

## Data Structures Used
| Structure | Where it is used |
|---|---|
| Linked list | Users, help requests, and each user's skills |
| Queue (FIFO) | Pending requests, the oldest request is reviewed first |
| Stack (LIFO) | Admin activity log (newest first) and undo for deleted skills |
| Recursion | Searching, counting, appending, removing, printing, freeing memory, input validation |

The Stack and the Queue are custom template classes built on linked nodes.

## Project Structure
- `batch_buddy_ds.cpp`: the whole program
- `CMakeLists.txt`: build configuration
- `users.txt` and `requests.txt`: created automatically at runtime (not in the repo)

## Build and Run
    g++ -std=c++17 -o batch_buddy batch_buddy_ds.cpp
    ./batch_buddy

Or open the folder in CLion and run the project target.
Tip: enable "Emulate terminal in output console" in the run configuration.

## Note
The admin password is hard-coded because this is an educational project.

## Author
Mahmoud Shukry, Computer Science and Cybersecurity, Al-Obour University
