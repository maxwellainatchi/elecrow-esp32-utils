// The web page served to the phone during Wi-Fi setup. Plain HTML that works without JavaScript
// (the one script only reveals the password), because captive-portal pop-ups are limited browsers.
#pragma once

static const char HEAD[] = R"html(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>)html";

// the project's name goes here

static const char STYLE[] = R"html(</title>
<style>
*{box-sizing:border-box}
body{margin:0 auto;max-width:440px;padding:28px 20px 40px;background:#fff;color:#111;font:17px/1.45 -apple-system,system-ui,Roboto,sans-serif}
h1{font:500 27px/1.2 Georgia,serif;margin:0 0 6px}
p{margin:0 0 18px;color:#555}
fieldset{border:0;margin:0 0 16px;padding:0}
label.n{display:flex;align-items:center;gap:12px;min-height:50px;padding:10px 2px;border-bottom:1px solid #ddd;overflow-wrap:anywhere}
label.n small{margin-left:auto;color:#666;white-space:nowrap}
input[type=radio],input[type=checkbox]{width:21px;height:21px;flex:none;accent-color:#111;margin:0}
input.t{display:block;width:100%;font:inherit;padding:12px;margin:6px 0 14px;border:1px solid #888;border-radius:8px;background:#fff;color:#111}
label.s{display:flex;align-items:center;gap:10px;margin:0 0 22px}
button{width:100%;font:inherit;font-weight:600;padding:14px;border:0;border-radius:8px;background:#111;color:#fff}
a{color:#111}
.e{color:#111;border-left:4px solid #b00020;padding:4px 0 4px 12px}
</style>)html";

static const char FOOT[] = "</body></html>";
