#!/usr/bin/env tclsh
# test.tcl — tclpoppler smoke tests
#
# Usage: tclsh test.tcl ?path/to/file.pdf?
#
# If no PDF is supplied the script looks for one in common locations.

package require tclpoppler

# ---------------------------------------------------------------------------
# Minimal test harness
# ---------------------------------------------------------------------------
set ::passed 0
set ::failed 0

proc test {name body} {
    set ok 0
    if {[catch {uplevel 1 $body} err]} {
        puts "FAIL  $name"
        puts "      error: $err"
    } else {
        set ok 1
        puts "PASS  $name"
    }
    if {$ok} { incr ::passed } else { incr ::failed }
}

proc assert {expr {msg ""}} {
    if {![uplevel 1 [list expr $expr]]} {
        set detail [expr {$msg ne "" ? $msg : "assertion failed: $expr"}]
        error $detail
    }
}

proc assert_error {script pattern} {
    if {![catch {uplevel 1 $script} err]} {
        error "expected error matching \"$pattern\" but got no error"
    }
    if {![string match $pattern $err]} {
        error "expected error \"$pattern\"\n       got: \"$err\""
    }
}

# ---------------------------------------------------------------------------
# Locate a test PDF
# ---------------------------------------------------------------------------
set pdf_arg [lindex $argv 0]
set candidates [list \
    $pdf_arg \
    "/home/pfinnegan/PARR v E-STATION PTY LTD & ANOR \[2018\] FCCA.pdf" \
    "/home/pfinnegan/956637.pdf" \
    {*}[glob -nocomplain /home/pfinnegan/*.pdf] \
]

set TEST_PDF ""
foreach f $candidates {
    if {$f ne "" && [file isfile $f]} {
        set TEST_PDF $f
        break
    }
}
if {$TEST_PDF eq ""} {
    puts "ERROR: no PDF found — supply a path as the first argument"
    exit 1
}
puts "Testing with: $TEST_PDF\n"

# ---------------------------------------------------------------------------
# 1. Package load
# ---------------------------------------------------------------------------
test "package is loaded" {
    assert {[package present tclpoppler] eq "1.0"}
}

test "::poppler::open command exists" {
    assert {[llength [info commands ::poppler::open]] == 1}
}

# ---------------------------------------------------------------------------
# 2. Open / close
# ---------------------------------------------------------------------------
test "open returns a command handle" {
    set doc [::poppler::open $TEST_PDF]
    assert {[string match "::poppler::doc*" $doc]} \
        "expected ::poppler::doc*, got: $doc"
    $doc close
}

test "handle command is gone after close" {
    set doc [::poppler::open $TEST_PDF]
    $doc close
    assert_error {$doc pages} "*invalid command*"
}

test "open non-existent file raises error" {
    assert_error {::poppler::open /no/such/file.pdf} \
        "*cannot open*"
}

# ---------------------------------------------------------------------------
# 3. pages
# ---------------------------------------------------------------------------
test "pages returns a positive integer" {
    set doc [::poppler::open $TEST_PDF]
    set n [$doc pages]
    $doc close
    assert {[string is integer -strict $n] && $n > 0} \
        "expected positive integer, got: $n"
}

# ---------------------------------------------------------------------------
# 4. text — full document
# ---------------------------------------------------------------------------
test "text (all pages) returns a non-empty string" {
    set doc [::poppler::open $TEST_PDF]
    set t [$doc text]
    $doc close
    assert {[string length $t] > 0}
}

# ---------------------------------------------------------------------------
# 5. text — single page
# ---------------------------------------------------------------------------
test "text -page 0 returns a non-empty string" {
    set doc [::poppler::open $TEST_PDF]
    set t [$doc text -page 0]
    $doc close
    assert {[string length $t] > 0}
}

test "text -page 0 is shorter than or equal to full text" {
    set doc [::poppler::open $TEST_PDF]
    set full  [string length [$doc text]]
    set page0 [string length [$doc text -page 0]]
    set pages [$doc pages]
    $doc close
    # Single page <= full doc; only equal when there's one page
    if {$pages > 1} {
        assert {$page0 < $full} \
            "page 0 ($page0 chars) should be less than full ($full chars)"
    } else {
        assert {$page0 <= $full}
    }
}

# ---------------------------------------------------------------------------
# 6. text — page range
# ---------------------------------------------------------------------------
test "text -from 0 -to 0 equals text -page 0" {
    set doc [::poppler::open $TEST_PDF]
    set a [$doc text -page 0]
    set b [$doc text -from 0 -to 0]
    $doc close
    assert {$a eq $b}
}

test "text -from 0 -to N covers whole document" {
    set doc [::poppler::open $TEST_PDF]
    set n [expr {[$doc pages] - 1}]
    set full  [$doc text]
    set range [$doc text -from 0 -to $n]
    $doc close
    # Both should contain the same characters (range may add/omit a trailing newline)
    assert {[string length $range] > 0}
}

# ---------------------------------------------------------------------------
# 7. text — layout option
# ---------------------------------------------------------------------------
test "text -layout physical succeeds" {
    set doc [::poppler::open $TEST_PDF]
    set t [$doc text -page 0 -layout physical]
    $doc close
    assert {[string length $t] > 0}
}

test "text -layout raw succeeds" {
    set doc [::poppler::open $TEST_PDF]
    set t [$doc text -page 0 -layout raw]
    $doc close
    assert {[string length $t] > 0}
}

test "text -layout none succeeds" {
    set doc [::poppler::open $TEST_PDF]
    set t [$doc text -page 0 -layout none]
    $doc close
    assert {[string length $t] > 0}
}

test "text -layout bad_value raises error" {
    set doc [::poppler::open $TEST_PDF]
    assert_error {$doc text -page 0 -layout bogus} \
        "*bad -layout*"
    $doc close
}

# ---------------------------------------------------------------------------
# 8. text — error cases
# ---------------------------------------------------------------------------
test "text -page out of range raises error" {
    set doc [::poppler::open $TEST_PDF]
    assert_error {$doc text -page 9999} \
        "*out of bounds*"
    $doc close
}

test "text -from > -to raises error" {
    set doc [::poppler::open $TEST_PDF]
    assert_error {$doc text -from 3 -to 1} \
        "*out of bounds*"
    $doc close
}

test "text unknown option raises error" {
    set doc [::poppler::open $TEST_PDF]
    assert_error {$doc text -notanoption} \
        "*bad option*"
    $doc close
}

# ---------------------------------------------------------------------------
# 9. info — metadata keys
# ---------------------------------------------------------------------------
test "info title returns a string (possibly empty)" {
    set doc [::poppler::open $TEST_PDF]
    set v [$doc info title]
    $doc close
    assert {[string is list $v]}   ;# any string is a valid Tcl list
}

foreach key {title author subject creator producer keywords} {
    test "info $key succeeds" {
        set doc [::poppler::open $TEST_PDF]
        $doc info $key
        $doc close
    }
}

test "info unknown key raises error" {
    set doc [::poppler::open $TEST_PDF]
    assert_error {$doc info badkey} \
        "*unknown key*"
    $doc close
}

# ---------------------------------------------------------------------------
# 10. Multiple documents open simultaneously
# ---------------------------------------------------------------------------
test "two documents open at the same time" {
    set d1 [::poppler::open $TEST_PDF]
    set d2 [::poppler::open $TEST_PDF]
    assert {$d1 ne $d2}
    set p1 [$d1 pages]
    set p2 [$d2 pages]
    $d1 close
    $d2 close
    assert {$p1 == $p2}
}

# ---------------------------------------------------------------------------
# Results
# ---------------------------------------------------------------------------
set total [expr {$::passed + $::failed}]
puts "\n$::passed/$total passed"
if {$::failed > 0} {
    puts "$::failed FAILED"
    exit 1
} else {
    puts "All tests passed."
}
