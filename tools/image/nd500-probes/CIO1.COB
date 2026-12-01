      * CIO1: terminal output and a text file with ND COBOL-85 K01.
      * DISPLAY of a literal, a number and a long line; a TEXT-FILE
      * (RECORDING MODE T, records separated by CR LF, ND-60.144.3
      * 5.3.1) written with WRITE (AFTER ADVANCING by default) and
      * WRITE BEFORE ADVANCING; closed, opened INPUT and read to the
      * end; one READ past the end. FILE STATUS shown after each step.
       IDENTIFICATION DIVISION.
       PROGRAM-ID. CIO1.
       ENVIRONMENT DIVISION.
       INPUT-OUTPUT SECTION.
       FILE-CONTROL.
           SELECT TF ASSIGN TO "CIO1-D:DATA"
               ORGANIZATION IS SEQUENTIAL
               FILE STATUS IS FS.
       DATA DIVISION.
       FILE SECTION.
       FD TF
           RECORDING MODE IS T
           RECORD CONTAINS 1 TO 40 CHARACTERS.
       01 TREC PIC X(40).
       WORKING-STORAGE SECTION.
       01 FS PIC XX VALUE "00".
       01 N PIC 9(4) VALUE 0.
       01 K PIC 9(4) VALUE 1234.
       01 EOF PIC 9 VALUE 0.
       01 LONGL PIC X(100) VALUE ALL "ABCDEFGHIJ".
       PROCEDURE DIVISION.
       MAIN.
           DISPLAY "ONE LINE".
           DISPLAY "NUMBER " K.
           DISPLAY LONGL.
           OPEN OUTPUT TF.
           DISPLAY "OPEN OUTPUT " FS.
           MOVE "FIRST LINE" TO TREC.
           WRITE TREC.
           MOVE "SECOND" TO TREC.
           WRITE TREC.
           MOVE "THIRD BEFORE" TO TREC.
           WRITE TREC BEFORE ADVANCING 1 LINE.
           MOVE "FOURTH BEFORE" TO TREC.
           WRITE TREC BEFORE ADVANCING 1 LINE.
           DISPLAY "WRITE " FS.
           CLOSE TF.
           DISPLAY "CLOSE " FS.
           OPEN INPUT TF.
           DISPLAY "OPEN INPUT " FS.
           PERFORM READ-ONE UNTIL EOF = 1.
           DISPLAY "RECORDS " N.
           READ TF AT END DISPLAY "PAST END " FS.
           CLOSE TF.
           DISPLAY "DONE".
           STOP RUN.
       READ-ONE.
           MOVE ALL "." TO TREC.
           READ TF AT END MOVE 1 TO EOF.
           IF EOF = 0
               ADD 1 TO N
               DISPLAY "[" TREC "] " FS
           ELSE
               DISPLAY "END " FS.
