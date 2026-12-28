# O'RLE is! - The incredibly fast and compact run-length encoding tool

# About
`orleis` analyzes byte sequences and applies [run-length encoding](https://en.wikipedia.org/wiki/Run-length_encoding) (RLE) adaptively

# Format
Every run of equal bytes is stored in one of two ways:
* Shorter than the current minimum of that byte: stored as is.
* Otherwise: the byte repeated minimum times, followed by the remaining count as [LEB128](https://en.wikipedia.org/wiki/LEB128).

The minimum is 1, 2 or 3 and adapts per byte value: runs of three or more push it down, shorter ones push it up.

A run often continues after being interrupted by a single other byte.
If this is likely for the byte of the last counted run, only the interrupting byte and the count of the continued run are stored, for as long as the run keeps continuing.

Encoder and decoder see the same runs, so none of these decisions need to be stored.

# Encoding
```
./orleis e < uncoded.dat > encoded.dat
```

# Decoding
```
./orleis d < encoded.dat > decoded.dat
```

# Compare
```
ls -l uncoded.dat encoded.dat decoded.dat
diff -q -s uncoded.dat decoded.dat
```

