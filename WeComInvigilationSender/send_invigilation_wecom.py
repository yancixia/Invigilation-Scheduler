# -*- coding: utf-8 -*-

"""
企业微信监考通知脚本

用法：
1. 把 Qt 项目导出的“统计.csv”放到本脚本同一个文件夹。
2. 在企业微信群里添加“群机器人”，复制 Webhook 地址。
3. 把 Webhook 地址填到 WEBHOOK_URL。
4. teacher_wecom_mapping.csv 可以填写老师姓名和企业微信 UserID，用来在群里 @ 老师。
5. 先运行脚本看预览。
6. 确认无误后，把 REALLY_SEND 改成 True，再运行一次正式发送。
"""

import csv
import json
import time
import urllib.request
from pathlib import Path


# ======================== 需要你填写的地方 ========================

# 这里就是读取统计 CSV 文件的位置。
STATISTICS_CSV = Path(__file__).with_name("统计.csv")

# 读取本脚本同文件夹里的“teacher_wecom_mapping.csv”，用于在群里 @ 老师。
TEACHER_WECOM_CSV = Path(__file__).with_name("teacher_wecom_mapping.csv")

# 企业微信群机器人 Webhook 地址。
# 在企业微信群右上角 ... -> 群机器人 -> 添加机器人 -> 复制 Webhook。
WEBHOOK_URL = "https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=576085d1-f65d-40bf-aa63-7886318c563b"

# False 表示只预览，不真正发送。确认无误后再改成 True。
REALLY_SEND = True

# 如果只想测试某一位老师，就写老师姓名；不限制就留空。
ONLY_TEACHER = ""

# ================================================================


def read_csv_file(file_path):
    """读取 CSV：兼容 UTF-8、GBK、GB18030。"""
    encodings = ["utf-8-sig", "gbk", "gb18030"]

    for encoding in encodings:
        try:
            with open(file_path, "r", encoding=encoding, newline="") as file:
                return list(csv.DictReader(file))
        except UnicodeDecodeError:
            continue

    raise Exception("CSV 文件编码不支持，请另存为 CSV UTF-8：" + str(file_path))


def read_teacher_userid():
    """读取 teacher_wecom_mapping.csv，得到：老师姓名 -> 企业微信 UserID。"""
    teacher_userid = {}

    if not TEACHER_WECOM_CSV.exists():
        return teacher_userid

    rows = read_csv_file(TEACHER_WECOM_CSV)
    for row in rows:
        name = row.get("teacher_name", "").strip()
        userid = row.get("wecom_userid", "").strip()
        if name and userid:
            teacher_userid[name] = userid

    return teacher_userid


def read_statistics():
    """读取统计.csv。这里专门匹配 Qt 项目导出的统计表头。"""
    result = []

    rows = read_csv_file(STATISTICS_CSV)
    for row in rows:
        name = row.get("姓名", "").strip()
        total_count = row.get("总监考次数", "").strip()
        extra_count = row.get("除了任课外的监考次数", "").strip()
        detail = row.get("监考明细（课程/时间/地点）", "").strip()

        if not name:
            continue
        if name.startswith("本系") or name in ["合计", "总计"]:
            continue
        if total_count == "0":
            continue
        if ONLY_TEACHER and name != ONLY_TEACHER:
            continue

        result.append({
            "name": name,
            "total_count": total_count,
            "extra_count": extra_count,
            "detail": detail,
        })

    return result


def make_message(info):
    """把一位老师的监考信息拼成企业微信消息正文。"""
    return (
        info["name"] + "老师，您好！\n\n"
        + "您本次共有 " + info["total_count"] + " 场监考，"
        + "其中非任课监考 " + info["extra_count"] + " 场。\n\n"
        + "监考明细：\n"
        + info["detail"] + "\n\n"
        + "请按时到达对应考场。"
    )


def request_json(url, data):
    """访问企业微信接口，并把返回内容转成字典。"""
    body = json.dumps(data, ensure_ascii=False).encode("utf-8")
    request = urllib.request.Request(url, data=body, headers={"Content-Type": "application/json"})

    with urllib.request.urlopen(request, timeout=20) as response:
        return json.loads(response.read().decode("utf-8"))


def send_wecom_message(content, userid):
    """通过企业微信群机器人发送消息。"""
    webhook_url = WEBHOOK_URL.strip()
    data = {
        "msgtype": "text",
        "text": {"content": content},
    }
    if userid:
        data["text"]["mentioned_list"] = [userid]

    result = request_json(webhook_url, data)

    if result.get("errcode") != 0:
        raise Exception("发送失败：" + str(result))


def main():
    print("正在读取统计文件：", STATISTICS_CSV)

    teacher_userid = read_teacher_userid()
    statistics = read_statistics()

    if not statistics:
        print("统计.csv 里没有需要发送的监考记录。")
        return

    if REALLY_SEND:
        webhook_url = WEBHOOK_URL.strip()
        if "这里填" in webhook_url or not webhook_url.startswith("https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key="):
            raise Exception("请先填写正确的企业微信群机器人 Webhook 地址。")
        print("当前是真实发送模式，会发送企业微信群机器人消息。")
    else:
        print("当前是预览模式，不会真正发送企业微信消息。")

    for info in statistics:
        teacher_name = info["name"]
        userid = teacher_userid.get(teacher_name, "")
        content = make_message(info)

        print("=" * 50)
        print("老师：", teacher_name)
        print("UserID：", userid if userid else "未填写，不会 @ 该老师")
        print(content)

        if REALLY_SEND:
            send_wecom_message(content, userid)
            print("已发送：", teacher_name)
            time.sleep(0.5)

    if not REALLY_SEND:
        print("=" * 50)
        print("预览结束。确认内容没问题后，把 REALLY_SEND 改成 True 再运行。")


if __name__ == "__main__":
    main()
