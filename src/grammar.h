#pragma once

inline constexpr auto grammar = R"PEG(
Document   <- Space Declaration* (Value Space)? !.
Declaration <- 'set' Gap Name Space '=' Space Value (Gap / !.)
Value      <- Integer / Text / Dictionary / Reference
Dictionary <- 'dict' Space '(' Depth Space (Field (Space ',' Space Field)*)? Space ')'
Field      <- Name Space '=' Space Value
Integer    <- < [+-]? ([1-9][0-9]* / '0') > ![a-zA-Z0-9]
Text       <- '[[' < (!']]' .)* > ']]'
Reference  <- '$' < [a-zA-Z]+ > '$'
Name       <- < [a-zA-Z]+ >
~Depth     <- ''
~Gap       <- [ \t\r\n]+
~Space     <- [ \t\r\n]*
)PEG";
