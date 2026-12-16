# DNA Sequence Length Search

A C++17 console application for the CAK2BAB2 Analysis of Algorithm Complexity project. This program searches DNA sequence records by length using iterative and recursive Binary Search.

## Dataset

This project uses the [DNA Sequence Dataset by Nagesh Singh Chauhan](https://www.kaggle.com/datasets/nageshsingh/dna-sequence-dataset).

The dataset files are included in the `data/` folder:

- `human.txt`
- `chimpanzee.txt`
- `dog.txt`

Each file contains DNA sequences and their corresponding class labels. The program reads tab-separated data with the header `sequence` and `class`.

The program calculates the length of each DNA sequence and sorts the records before searching.

## Build and Run (Windows)

Requirements:
- GCC compiler (C++17 support).
- Windows 10 or Windows 11.

Install GCC, for example through MSYS2 UCRT64, and make sure its `bin` folder is added to `PATH`.

Run the build script:

```bat
build_windows.bat
```

This compiles the application and runs the correctness tests.

Start the application:

```bat
dna_search.exe
```

Choose option 1 to load the dataset, then use the menu to search for DNA sequences or run the benchmark.

To run the benchmark directly:

```bat
dna_search.exe --benchmark data results
```

The benchmark exports CSV files into the `results/` folder.

## Algorithms

The application implements two versions of Binary Search:

| Algorithm | Time Complexity | Auxiliary Space |
|---|---|---|
| Iterative Binary Search | O(log n) | O(1) |
| Recursive Binary Search | O(log n) | O(log n) |

Both implementations find the first record whose sequence length is greater than or equal to the target. The program then retrieves all records with the requested length.

The complete search operation takes O(log n + k), where k is the number of matching records.

## Project Structure

- `include/` — Header files and function declarations.
- `src/` — Main application, dataset loader, search algorithms, and benchmark.
- `tests/` — Correctness tests.
- `data/` — DNA sequence dataset.
- `results/` — Benchmark output and generated CSV files.

## Project Information

Course: CAK2BAB2 — Analysis of Algorithm Complexity

Topic: Binary Search (Iterative and Recursive)

Domain: Bioinformatics

Class: IF-49-INT (YRM)

## References

N. S. Chauhan, [DNA Sequence Dataset](https://www.kaggle.com/datasets/nageshsingh/dna-sequence-dataset), Kaggle.