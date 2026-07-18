# -*- coding: utf-8 -*-

"""
监考安排邮件通知脚本

用法：
1. 把 Qt 项目导出的“统计.csv”放到本脚本同一个文件夹。
2. 在 teacher_email_mapping.csv 里填写老师姓名和邮箱。
3. 先运行脚本看预览。
4. 确认无误后，把 REALLY_SEND 改成 True，再运行一次正式发送。
"""

import csv
import smtplib
import time
from email.header import Header
from email.mime.text import MIMEText
from email.utils import formataddr
from pathlib import Path


# ======================== 需要你填写的地方 ========================

# 读取本脚本同文件夹里的“统计.csv”
STATISTICS_CSV = Path(__file__).with_name("统计.csv")

# 读取本脚本同文件夹里的“teacher_email_mapping.csv”
TEACHER_EMAIL_CSV = Path(__file__).with_name("teacher_email_mapping.csv")

# 发件邮箱。示例：123456@qq.com
SENDER_EMAIL = "3499431547@qq.com"

# 邮箱授权码，不是邮箱登录密码。
# QQ 邮箱、163 邮箱都需要在邮箱设置里开启 SMTP，然后生成授权码。
SENDER_PASSWORD = "iartnozyvpwgdbdf"

# 如果你用 QQ 邮箱，保持这两个不变。
SMTP_SERVER = "smtp.qq.com"
SMTP_PORT = 465

# False 表示只预览，不真正发送。确认无误后再改成 True。
REALLY_SEND = True

# 如果只想测试某一位老师，就写老师姓名；不限制就留空。
ONLY_TEACHER = ""

# ================================================================


def read_csv_file(file_path):
    """读取 CSV：兼容 UTF-8、GBK、GB18030，避免 Excel/WPS 保存后中文乱码或报错。"""
    encodings = ["utf-8-sig", "gbk", "gb18030"]

    for encoding in encodings:
        try:
            with open(file_path, "r", encoding=encoding, newline="") as file:
                return list(csv.DictReader(file))
        except UnicodeDecodeError:
            continue

    raise Exception("CSV 文件编码不支持，请另存为 CSV UTF-8：" + str(file_path))


def read_teacher_email():
    """读取 teacher_email_mapping.csv，得到：老师姓名 -> 邮箱。"""
    teacher_email = {}

    rows = read_csv_file(TEACHER_EMAIL_CSV)
    for row in rows:
        name = row.get("teacher_name", "").strip()
        email = row.get("email", "").strip()
        if name and email:
            teacher_email[name] = email

    return teacher_email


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


def make_email_content(info):
    """把一位老师的监考信息拼成邮件正文。"""
    return (
        info["name"] + "老师，您好！\n\n"
        + "您本次共有 " + info["total_count"] + " 场监考，"
        + "其中非任课监考 " + info["extra_count"] + " 场。\n\n"
        + "监考明细：\n"
        + info["detail"] + "\n\n"
        + "请按时到达对应考场。\n"
    )


def send_email(receiver_email, subject, content):
    """发送一封邮件。"""
    message = MIMEText(content, "plain", "utf-8")
    message["From"] = formataddr(("监考安排系统", SENDER_EMAIL))
    message["To"] = receiver_email
    message["Subject"] = Header(subject, "utf-8")

    server = smtplib.SMTP_SSL(SMTP_SERVER, SMTP_PORT)
    server.login(SENDER_EMAIL, SENDER_PASSWORD)
    server.sendmail(SENDER_EMAIL, [receiver_email], message.as_string())
    server.quit()


def main():
    print("正在读取：", STATISTICS_CSV)

    statistics = read_statistics()
    teacher_email = read_teacher_email()

    if not statistics:
        print("统计.csv 里没有需要发送的监考记录。")
        return

    if REALLY_SEND:
        print("当前是真实发送模式，会发送邮件。")
    else:
        print("当前是预览模式，不会真正发送邮件。")

    for info in statistics:
        name = info["name"]
        receiver_email = teacher_email.get(name, "")

        if not receiver_email:
            print("跳过：", name, "，因为 teacher_email_mapping.csv 里没有他的邮箱。")
            continue

        subject = "监考安排通知"
        content = make_email_content(info)

        print("=" * 50)
        print("老师：", name)
        print("邮箱：", receiver_email)
        print("主题：", subject)
        print(content)

        if REALLY_SEND:
            send_email(receiver_email, subject, content)
            print("已发送：", name)
            time.sleep(0.5)

    if not REALLY_SEND:
        print("=" * 50)
        print("预览结束。确认内容没问题后，把 REALLY_SEND 改成 True 再运行。")


if __name__ == "__main__":
    main()
