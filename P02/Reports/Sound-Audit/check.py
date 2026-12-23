from pathlib import Path
import subprocess, sys, tempfile
here=Path(__file__).resolve().parent
server=subprocess.Popen([sys.executable,'-B',here/'audit.py','--test'],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
try:
    print(server.stdout.readline())
    with tempfile.TemporaryDirectory(dir=here,ignore_cleanup_errors=True) as tmp:
        import threading
        browser=subprocess.Popen([r'C:\Program Files\Google\Chrome\Application\chrome.exe','--headless','--disable-gpu','--no-first-run','--user-data-dir='+tmp,'--autoplay-policy=no-user-gesture-required','http://127.0.0.1:49291/'],stderr=subprocess.DEVNULL)
        timer=threading.Timer(60,server.terminate)
        timer.start()
        try:
            result=server.stdout.readline().strip()
            print(result)
            assert result==b'/result/pass82'
        finally:
            timer.cancel()
            browser.terminate()
            browser.wait()
finally:
    server.terminate()
    server.wait()
