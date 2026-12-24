// Prints the CRCs of files, calculated by the Go standard library, in the format of the checksum program.
package main

import (
	"fmt"
	"hash/crc32"
	"hash/crc64"
	"log"
	"os"
)

func main() {
	for _, name := range os.Args[1:] {
		data, err := os.ReadFile(name)
		if err != nil {
			log.Fatal(err)
		}
		fmt.Printf("%08x  %s\n", crc32.ChecksumIEEE(data), name)
		fmt.Printf("%08x  %s\n", crc32.Checksum(data, crc32.MakeTable(crc32.Castagnoli)), name)
		fmt.Printf("%016x  %s\n", crc64.Checksum(data, crc64.MakeTable(crc64.ISO)), name)
		fmt.Printf("%016x  %s\n", crc64.Checksum(data, crc64.MakeTable(crc64.ECMA)), name)
	}
}
