# Memory-Efficient Versioned File Indexer
**CS253 Assignment 1**

---

## Overview

This program builds a word-level frequency index over large text files using a fixed-size buffer, ensuring memory usage stays independent of file size. It supports three query types: word count, word frequency diff between two versions, and top-K most frequent words.

---

## How to Compile

```bash
g++ -O2 -std=c++17 -o analyzer rollnumber_firstname.cpp
```

---

## How to Run

### Word Count Query
```bash
./analyzer --file dataset_v1.txt --version v1 --buffer 512 --query word --word error
```

### Top-K Query
```bash
./analyzer --file dataset_v1.txt --version v1 --buffer 512 --query top --top 10
```

### Difference Query
```bash
./analyzer --file1 dataset_v1.txt --version1 v1 \
           --file2 dataset_v2.txt --version2 v2 \
           --buffer 512 --query diff --word error
```

---

## Command-Line Arguments

| Flag | Description |
|------|-------------|
| `--file <path>` | Input file (word/top queries) |
| `--file1 <path>` | First input file (diff query) |
| `--file2 <path>` | Second input file (diff query) |
| `--version <name>` | Version name (word/top queries) |
| `--version1 <name>` | First version name (diff query) |
| `--version2 <name>` | Second version name (diff query) |
| `--buffer <kb>` | Buffer size in KB (256–1024) |
| `--query <type>` | `word` / `diff` / `top` |
| `--word <token>` | Target word (word/diff queries) |
| `--top <k>` | Number of top results (top query) |

---

## Classes

| Class | Responsibility |
|-------|---------------|
| `BufferedReader` | Reads file in fixed-size chunks |
| `Tokenizer` | Extracts alphanumeric tokens from the stream |
| `Indexer` | Stores word → frequency mapping |
| `VersionManager` | Manages multiple named Indexer instances |
| `Query` (abstract) | Base class for all query types |
| `WordCountQuery` | Returns count of a word in a version |
| `DiffQuery` | Returns frequency difference across two versions |
| `TopKQuery` | Returns top-K most frequent words |

---

## Constraints

- Buffer size: 256 KB – 1024 KB
- Words are case-insensitive alphanumeric sequences
- Memory grows only with the number of unique words, not file size

---

## Output

Each run prints:
- Query result (count / diff / top-K list)
- Buffer size used (KB)
- Total execution time (seconds)
