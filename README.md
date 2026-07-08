# Readers-Writers Synchronization using Semaphores

## Description

This project implements the **Readers-Writers Problem** using POSIX threads and semaphores in C.

The following synchronization algorithms are implemented:

* Writer Preference
* Fair Readers-Writers

The program compares their performance based on the average and worst waiting time of reader and writer threads.

---

## Input Format

Input is provided through the file **`inp-params.txt`**.

The input file contains six integers in the following order:

`num_readers  num_writers  reader_iterations  writer_iterations  mean_CS_time(ms)  mean_remainder_time(ms)`

---

## Compilation

Compile the program using:

```bash
gcc main.c writer_rw.c fair_rw.c -o rw -pthread -lm
```

---

## Execution

Run the program using:

```bash
./rw
```

---

## Output Files

The program generates the following files:

1. `log-writer.txt` – Execution log for the Writer Preference algorithm.
2. `log-fair.txt` – Execution log for the Fair Readers-Writers algorithm.
3. `stats.txt` – Average and worst waiting time statistics for both algorithms.

---

## Note

* Ensure that `inp-params.txt` is present in the same directory as the executable.
* Output files are generated automatically when the program is executed.
