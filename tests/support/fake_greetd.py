"""An invented greetd, with the messages of greetd-ipc(7). It knows a few accounts and starts nothing.

Usage: fake_greetd.py SOCKET

It writes "ready", and then each request, one JSON object in each line, without what the person answered to a secret
question: only whether it was right. A line of its input is an order: "ask QUESTION ANSWER" puts another question after the
password, "tell KIND TEXT" says something before it, "refuse" does not start sessions, "accept" does again, "slow
MILLISECONDS" waits before the verdict, "mute" stops answering and "end" closes the connection. The words of each order are
separated by tabs.
"""

import json
import os
import selectors
import socket
import struct
import sys
import time

PASSWORDS = {"visitante": "onda azul", "marina": "farol 42"}


class Greetd:
    def __init__(self, path):
        self.listener = socket.socket(socket.AF_UNIX)
        self.listener.bind(path)
        self.listener.listen()
        self.selector = selectors.DefaultSelector()
        self.selector.register(self.listener, selectors.EVENT_READ, self.accept)
        self.selector.register(sys.stdin, selectors.EVENT_READ, self.hear)
        self.connection = None
        self.heard = b""
        self.extra = []
        self.words = []
        self.refuses = self.is_mute = False
        self.wait = 0
        self.user = ""
        self.questions = []
        self.ready = False

    def accept(self, _file):
        # greetd only has one greeter at a time.
        self.connection, _ = self.listener.accept()
        self.heard = b""
        self.selector.register(self.connection, selectors.EVENT_READ, self.read)

    def leave(self):
        if self.connection:
            self.selector.unregister(self.connection)
            self.connection.close()
            self.connection = None

    def read(self, connection):
        data = connection.recv(65536)
        if not data:
            self.leave()
            return
        self.heard += data
        while len(self.heard) >= 4:
            size, = struct.unpack("=I", self.heard[:4])
            if len(self.heard) < 4 + size:
                return
            request = json.loads(self.heard[4:4 + size])
            self.heard = self.heard[4 + size:]
            self.answer(request)

    def send(self, **answer):
        if self.is_mute or not self.connection:
            return
        text = json.dumps(answer).encode()
        self.connection.sendall(struct.pack("=I", len(text)) + text)

    def next_question(self):
        if self.questions:
            kind, text, _ = self.questions[0]
            self.send(type="auth_message", auth_message_type=kind, auth_message=text)
        else:
            self.ready = True
            self.send(type="success")

    def answer(self, request):
        kind = request["type"]
        if kind == "post_auth_message_response":
            question = self.questions.pop(0) if self.questions else None
            right = question is not None and (question[2] is None or question[2] == request.get("response"))
            self.report(type=kind, right=right, given="response" in request)
            if not right:
                time.sleep(self.wait / 1000)
                self.questions = []
                self.send(type="error", error_type="auth_error", description="pam_authenticate: AUTH_ERR")
            else:
                self.next_question()
            return
        self.report(**request)
        if kind == "create_session":
            if self.user:
                self.send(type="error", error_type="error", description="a session is already being configured")
                return
            self.user = request["username"]
            # PAM asks the same for an account that does not exist, and says no in the end.
            password = PASSWORDS.get(self.user, object())
            self.questions = [(kind, text, None) for kind, text in self.words]
            self.questions += [("secret", "Password: ", password)] + self.extra
            self.next_question()
        elif kind == "start_session":
            if not self.ready or self.refuses:
                self.send(type="error", error_type="error", description="the session could not be opened")
            else:
                self.send(type="success")
        elif kind == "cancel_session":
            self.user = ""
            self.ready = False
            self.questions = []
            self.send(type="success")
        else:
            self.send(type="error", error_type="error", description="unknown request")

    @staticmethod
    def report(**what):
        print(json.dumps(what, ensure_ascii=False), flush=True)

    def hear(self, file):
        line = file.readline()
        if not line:
            raise SystemExit
        order, *words = line.rstrip("\n").split("\t")
        match order:
            case "ask":
                self.extra.append(("visible", words[0], words[1]))
            case "tell":
                self.words.append((words[0], words[1]))
            case "refuse":
                self.refuses = True
            case "accept":
                self.refuses = False
            case "slow":
                self.wait = int(words[0])
            case "mute":
                self.is_mute = True
            case "end":
                self.leave()
            case _:
                raise ValueError(order)
        self.report(type="obeyed")

    def run(self):
        self.report(type="ready")
        while True:
            for key, _ in self.selector.select():
                key.data(key.fileobj)


if __name__ == "__main__":
    try:
        Greetd(sys.argv[1]).run()
    finally:
        os.unlink(sys.argv[1])
