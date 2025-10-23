def user_register(username, password):
    if len(password) >= 6:
        print(f"用户{username}注册成功！")
        return True
    else:
        print("密码长度不足6位，注册失败！")
        return False