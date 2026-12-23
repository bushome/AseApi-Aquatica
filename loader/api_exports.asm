; One jump per API function that version.dll passes on. version.def gives each its export name, Loader.cpp fills in the
; addresses. They are real code, not export forwarders: plugins protected with Themida look up their imports themselves
; and take a forwarder's text for the function.
.code
extern apiProcs:QWORD

ApiExport macro index
	ApiExport&index& proc
		db 48h ; the same encoding Windows uses for its own passed-on functions
		jmp qword ptr apiProcs[index*8]
	ApiExport&index& endp
endm

ApiExport 0
ApiExport 1
ApiExport 2
ApiExport 3
ApiExport 4
ApiExport 5
ApiExport 6
ApiExport 7
ApiExport 8
ApiExport 9
ApiExport 10
ApiExport 11
ApiExport 15
ApiExport 16
ApiExport 17
ApiExport 18
ApiExport 19
ApiExport 20
ApiExport 21
ApiExport 22
ApiExport 23
ApiExport 24
ApiExport 25
ApiExport 26
ApiExport 27
ApiExport 28
ApiExport 29
ApiExport 30
ApiExport 31
ApiExport 32
ApiExport 33
ApiExport 34
ApiExport 35
ApiExport 36
ApiExport 37
ApiExport 38
ApiExport 39
ApiExport 40
ApiExport 41
ApiExport 42
ApiExport 43
ApiExport 44
ApiExport 45
ApiExport 46
ApiExport 47
ApiExport 48
ApiExport 49
ApiExport 50
ApiExport 51
ApiExport 52
ApiExport 53
ApiExport 54
ApiExport 55
ApiExport 56
ApiExport 57
ApiExport 58
ApiExport 59
ApiExport 60
ApiExport 61
ApiExport 62
ApiExport 63
ApiExport 64
ApiExport 65
ApiExport 66
ApiExport 67
ApiExport 68
ApiExport 69
ApiExport 70
ApiExport 71
ApiExport 72
ApiExport 73
ApiExport 74
ApiExport 75
ApiExport 76
ApiExport 77
ApiExport 78
ApiExport 79
ApiExport 80
ApiExport 81
ApiExport 82
ApiExport 83
ApiExport 84
ApiExport 85
ApiExport 86
ApiExport 87

end
