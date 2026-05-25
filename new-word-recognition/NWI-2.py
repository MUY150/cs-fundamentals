import re
from collections import Counter, defaultdict
from math import log
import csv
from multiprocessing import Pool,current_process

# 加载词典文件，返回一个词典，其中键是词语，值是已统计的词语出现次数。
def load_dictionary(filename):
    dictionary = {}
    with open(filename, 'r', encoding='utf-8') as file:
        for line in file:
            parts = line.strip().split('\t')
            if len(parts) == 2:
                word, freq = parts
                dictionary[word] = int(freq)
    return dictionary

# 去除文本中的噪声，包括特殊字符和数字。
def clean_text(text):
    text = re.sub(r'[^\u4e00-\u9fa5]+', '', text)  # 保留中文字符
    text = re.sub(r'\d+', '', text)  # 去除数字
    return text

# 加载语料库文件。
def load_corpus(file_path):
    with open(file_path, 'r', encoding='utf-8') as file:
        return file.read()

# 预处理语料库，包括加载和清洗文本。
def preprocess_corpus(file_path):
    text = load_corpus(file_path)
    return clean_text(text)

# 对文本进行汉字的划分。
def tokenize(text):
    return [char for char in text]

# 生成n-gram。
def generate_ngrams(segmented_text, n=2):
    return [tuple(segmented_text[i:i+n]) for i in range(len(segmented_text)-n+1)]

# 计算两个字的互信息。
def mutual_information(word1, word2, word_freq, bigram_freq):
    w_total = sum(word_freq.values())
    bi_total = sum(bigram_freq.values())
    p_word1 = word_freq.get(word1, 0) / w_total
    p_word2 = word_freq.get(word2, 0) / w_total
    p_word12 = bigram_freq.get((word1, word2), 0) / bi_total
    return p_word12 * log(p_word12 / (p_word1 * p_word2), 2) if p_word1 > 0 and p_word2 > 0 else 0

# 计算熵。
def entropy(freq_dict):
    total = sum(freq_dict.values())
    return -sum((count / total) * log(count / total, 2) for count in freq_dict.values())

# 计算所有词的左右熵。
def calculate_entropies(words, bigram_freq):
    left_contexts = defaultdict(Counter)
    right_contexts = defaultdict(Counter)
    
    for bigram, freq in bigram_freq.items():
        left_contexts[bigram[0]][bigram[1]] += freq
        right_contexts[bigram[1]][bigram[0]] += freq
    
    args_list = [(word, left_contexts, right_contexts) for word in words]
    
    with Pool() as pool:
        results = pool.map(calculate_entropy_for_word, args_list)
    
    entropy_dict = {word: (left_entropy, right_entropy) for word, left_entropy, right_entropy in results}
    return entropy_dict

# 计算单个词的左右熵。
def calculate_entropy_for_word(args):
    word, left_contexts, right_contexts = args
    left_entropy = entropy(left_contexts[word])
    right_entropy = entropy(right_contexts[word])
    # print(f"Task is running on process {current_process().pid}")
    return word, left_entropy, right_entropy

# 根据互信息和熵的阈值筛选新词。
def select_new_words(left_entropy, right_entropy, mi_scores, dictionary, threshold_mi, threshold_entropy):
    new_words = []
    for word in left_entropy:
        if word not in dictionary and (left_entropy[word] > threshold_entropy and right_entropy[word] > threshold_entropy):

            if any(value > threshold_mi for (char1,char2),value in mi_scores.items() if (char1+char2)==word):
                new_words.append(word)
    return new_words


# 主函数，执行新词识别流程。
def main(file_path, dictionary_path):
    text = preprocess_corpus(file_path)
    chars = tokenize(text)
    char_freq = Counter(chars)
    bigrams_chars = generate_ngrams(chars, n=2)
    bigram_freq = Counter(bigrams_chars)
    dictionary = load_dictionary(dictionary_path)
    mi_scores = {bigram: mutual_information(bigram[0], bigram[1], char_freq, bigram_freq) for bigram in bigram_freq}
    
    

    words=[char1+char2 for char1,char2 in bigrams_chars]
    bigrams_words=generate_ngrams(words,n=2)
    bigram_wfreq=Counter(bigrams_words)
    entropy_results = calculate_entropies(words, bigram_wfreq)
    left_entropy = {word: result[0] for word, result in entropy_results.items()}
    right_entropy = {word: result[1] for word, result in entropy_results.items()}
    
    all_new_words = select_new_words(left_entropy, right_entropy, mi_scores, {}, threshold_mi=5e-3, threshold_entropy=2)
    filtered_new_words = select_new_words(left_entropy, right_entropy, mi_scores, dictionary, threshold_mi=5e-3, threshold_entropy=2)
    
    with open('all_new_words.csv', 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f)
        writer.writerow(['所有潜在新词'])
        writer.writerows([[word] for word in all_new_words])
    
    with open('filtered_new_words.csv', 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f)
        writer.writerow(['考虑旧词典的新词'])
        writer.writerows([[word] for word in filtered_new_words])

# 程序入口点。
if __name__ == "__main__":
    file_path = "《第七天》.txt"
    dictionary_path = "wordfreq.txt"
    main(file_path, dictionary_path)