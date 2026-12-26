import socket,sys
d=open(sys.argv[1],'rb').read(); k=socket.create_connection(('192.168.2.62',9021),5); k.sendall(d); k.shutdown(socket.SHUT_WR); k.settimeout(3)
try: print('elfldr:',k.recv(4096)[:500])
except Exception as e: print('elfldr: sessiz (',type(e).__name__,')')
