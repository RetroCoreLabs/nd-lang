# RSH-CLIEN-D01 - remote shell client (TCP/IP)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** RSH client, ND-211154 version D01 (it prints `ND-211154D01 - April 18, 1990`). No
manual for it was found.

**What it is for:** running a command on another computer over TCP/IP, as the Unix `rsh` does.

**Status in sintranx:** it starts and prints its help. No host was tried: sintranx has no network.
Not compared with real SINTRAN III.

## Where it is

`(TCP-IP)RSH-CLIEN-D01:PROG` in the test root.

## Start it

Type `(TCP-IP)RSH-CLIEN-D01`. It prints `RSH CLIENT  ND-211154D01 - April 18, 1990` and the prompt
`Rsh>`. Type `help`: it prints

```
 Usage 1: rsh SP host SP user SP > file SP command CR
 Usage 2: rsh CR
          host SP user SP > file SP command CR
```

the meaning of each part, `Note: in Usage 1 command is always converted to lower case`, and goes
back to `@`.

## What does not work yet

- No remote command can run, because sintranx has no network.
