with open("answers.txt") as f:
    answers = f.read().split('\n')
    answers.pop()
with open("words.txt") as f:
    words = f.read().split('\n')
    words.pop()
for answer in answers:
    Answer = answer[0].upper() + answer[1:]
    try:
        words[words.index(answer)] = Answer
    except ValueError:
        words.append(Answer)
with open("src/word_list.txt",'w') as f:
    f.write('\n'.join(sorted(words, key=str.casefold))+'\n')
