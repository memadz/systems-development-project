const express = require('express');
const nodemailer = require('nodemailer');
const cors = require('cors');
const dotenv = require('dotenv');
const fs = require('fs');
const bcrypt = require('bcrypt');

dotenv.config();

const { EMAIL_USER, EMAIL_PASS, JWT_SECRET } = process.env;
if (!EMAIL_USER || !EMAIL_PASS || !JWT_SECRET) {
  console.error('Please set EMAIL_USER, EMAIL_PASS, and JWT_SECRET in your .env file');
  process.exit(1);
}

const app = express();
app.use(cors());
app.use(express.json());

const USERS_FILE = './users.json';

function loadUsers() {
  try {
    const data = fs.readFileSync(USERS_FILE);
    return JSON.parse(data);
  } catch {
    return {}; // return empty object if file doesn't exist
  }
}

function saveUsers(users) {
  fs.writeFileSync(USERS_FILE, JSON.stringify(users, null, 2));
}

const transporter = nodemailer.createTransport({
  service: 'gmail',
  auth: {
    user: process.env.EMAIL_USER,
    pass: process.env.EMAIL_PASS
  }
});

// User Registration Endpoint
app.post('/register', async (req, res) => {
  const { username, password } = req.body;
  if (!username || !password) return res.status(400).send('Username and password are required.');

  const users = loadUsers();
  if (users[username]) return res.status(409).send('Username already exists.');

  const passwordHash = await bcrypt.hash(password, 10);
  users[username] = { passwordHash };
  saveUsers(users);

  res.send('User registered successfully.');
});

// User Login Endpoint
app.post('/login', async (req, res) => {
  const { username, password } = req.body;
  if (!username || !password) return res.status(400).send('Username and password are required.');

  const users = loadUsers();
  const user = users[username];
  if (!user) return res.status(401).send('Invalid username or password.');

  const valid = await bcrypt.compare(password, user.passwordHash);
  if (!valid) return res.status(401).send('Invalid username or password.');

  res.send('Login successful.');
});

// Alert Email Endpoint
app.post('/send-alert', (req, res) => {
  const { to, subject, text } = req.body;

  const mailOptions = {
    from: process.env.EMAIL_USER,
    to,
    subject,
    text
  };

  transporter.sendMail(mailOptions, (err, info) => {
    if (err) return res.status(500).send(err.toString());
    res.send('Email sent: ' + info.response);
  });
});

app.get('/', (req, res) => {
  res.send('Server is running!');
});

const PORT = process.env.PORT || 3000;
app.listen(PORT, () => console.log(`Server running on port ${PORT}`));
