def load_dictionary(filename):
    """
    加载词典文件，返回一个词典，其中键是词语，值是已统计的词语出现次数。
    """
    dictionary = {}
    with open(filename, 'r', encoding='utf-8') as file:
        first_line=file.readline()
        # print(first_line)
        max_match_len=0
        for line in file:
            parts = line.strip().split('\t')
            if len(parts) == 2:
                word, freq = parts
                dictionary[word] = int(freq)
                if len(word)>max_match_len:
                    max_match_len=len(word)
    return dictionary,max_match_len

def forward_max_match(sentence, dictionary,max):
    """
    正向最大匹配法
    """
    segment_list = []                      #存放分词后的分词词组

    #例句不为空时，循环地进行分词操作
    while len(sentence) >= 1:
        max_match_len=max
        #当匹配单词长度大于1时，循环判断分词
        while max_match_len > 1:

            #判断前 max_match_len 个字符是否存在于字典
            if sentence[0:max_match_len] in dictionary:
                segment_list.append(sentence[0:max_match_len])              #追加到分词词组中
                sentence = sentence[max_match_len:len(sentence)]            #将符合的词语从原例句中截取
                break                   #退出循环，重新从max_match_len最长匹配数开始匹配截取

            max_match_len -= 1          #max_match_len累减，开始匹配4个字符，3个字符。。。

        #只剩下一个汉字时，说明当前不再存在任何符合的词语，直接截取一个汉字作为词组
        if max_match_len == 1:
            segment_list.append(sentence[0:1])          #追加单个汉字词语
            sentence = sentence[1:len(sentence)]        #截取例句
    return segment_list


def backward_max_match(sentence, dictionary,max):
    """
    逆向最大匹配法
    """
    segment_list = []                      #存放分词后的分词词组

    #例句不为空时，循环地进行分词操作
    while len(sentence) >= 1:
        max_match_len=max
        #当匹配单词长度大于1时，循环判断分词
        while max_match_len > 1:

            #判断前 max_match_len 个字符是否存在于字典
            if sentence[-max_match_len:] in dictionary:
                segment_list.append(sentence[-max_match_len:])              #追加到分词词组中
                sentence = sentence[:-max_match_len]            #将符合的词语从原例句中截取
                break                   #退出循环，重新从max_match_len最长匹配数开始匹配截取

            max_match_len -= 1          #max_match_len累减
        #只剩下一个汉字时，说明当前不再存在任何符合的词语，直接截取一个汉字作为词组
        if max_match_len == 1:
            segment_list.append(sentence[-1:])          #追加单个汉字词语
            sentence = sentence[:-1]                    #截取例句

    return segment_list


def bidirectional_max_match(sentence, dictionary, max_match_len):
    fmm_result = forward_max_match(sentence, dictionary, max_match_len)
    bmm_result = backward_max_match(sentence, dictionary, max_match_len)
    
    # 计算两种分词方案的总词频
    fmm_freq = sum(dictionary[word] for word in fmm_result if word in dictionary)
    bmm_freq = sum(dictionary[word] for word in bmm_result if word in dictionary)
    
    # 选择总词频最高的分词方案
    if fmm_freq > bmm_freq:
        common_words= fmm_result
    else:
        common_words= bmm_result
    
    #对匹配出来的词做标注
    result=''
    for word in common_words:
        if  word in dictionary:
            result=result+f'[{word}]'+' '
        else:
            result=result+' '.join(word)+' '

    #返回标注后结果
    return result
    

def split_into_sentences(text, sentence_delimiters):
    """
    分句函数，根据指定的句末标点符号进行分句
    """
    sentences = []
    temp_sentence = ''
    for char in text:
        temp_sentence += char
        if char in sentence_delimiters:
            temp_sentence = ''.join(filter(lambda x: x not in '，。！？、《》（）【】“”‘’', temp_sentence))
            sentences.append(temp_sentence)
            temp_sentence = ''
    if temp_sentence:
        temp_sentence = ''.join(filter(lambda x: x not in '，。！？、《》（）【】“”‘’', temp_sentence))
        sentences.append(temp_sentence)
    return sentences

def main():
    dictionary,max_match_len = load_dictionary('wordfreq.txt')
    with open('test.txt', 'r', encoding="utf-8") as file:
        lines = file.readlines()
    sentence = ''.join(line.strip() for line in lines if line.strip())
    
    # test_word='武汉市长'
    # if test_word in dictionary:
    #     print(test_word,"zai")
    # else:
    #     print(test_word,"buzai")
    # exit(0)
    # 分句
    sentence_delimiters = set('。？！')
    sentences = split_into_sentences(sentence, sentence_delimiters)
    # 逐句分词并标记
    for sentence in sentences:
        result = bidirectional_max_match(sentence, dictionary,max_match_len)
        print(result,'\n')

if __name__ == '__main__':
    main()